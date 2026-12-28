// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

// The main screen as a target of the brightness dial: the conversions of DDC/CI values, and the link with a fake screen: the level is read once, the write comes
// once after the dial has rested and never twice with the same level, and a screen that does not answer stays unavailable. Never touches a real screen.
#include "FakeTransport.h"
#include "MonitorBrightness.h"
#include "MonitorProbe.h"
#include "PagesController.h"
#include "TileRenderer.h"

#include <galleon/StreamDeck.h>

#include <QSignalSpy>
#include <QTest>

#include <atomic>
#include <memory>
#include <mutex>
#include <vector>

using namespace galleond;

namespace {

class FakeMedia final : public MediaController
{
public:
    [[nodiscard]] State state() const override { return State::Stopped; }
    [[nodiscard]] NowPlaying nowPlaying() const override { return {}; }
    void playPause() override {}
    void next() override {}
    void previous() override {}
    void stop() override {}
    void changeVolume(int /*percent*/) override {}
    void seek(int /*seconds*/) override {}
    void toggleShuffle() override {}
    void cycleRepeat() override {}
    void toggleMute() override {}
    void raisePlayer() override {}
    void toggleFullscreen() override {}
    void restartTrack() override {}
    [[nodiscard]] bool shuffleOn() const override { return false; }
    [[nodiscard]] Loop loopMode() const override { return Loop::None; }
};

// A screen that answers (or not) and remembers what was written to it, from the thread of the link.
class FakeScreen final : public MonitorDevice
{
public:
    [[nodiscard]] std::optional<int> readPercent() override
    {
        ++reads;
        return answers ? std::optional<int>(held) : std::nullopt;
    }
    [[nodiscard]] bool writePercent(int percent) override
    {
        const std::scoped_lock lock(mutex);
        written.push_back(percent);
        held = percent;
        return true;
    }
    [[nodiscard]] std::vector<int> writes()
    {
        const std::scoped_lock lock(mutex);
        return written;
    }
    [[nodiscard]] QString description() const override { return QStringLiteral("fake screen"); }
    [[nodiscard]] QString lastProblem() const override { return answers ? QString() : QStringLiteral("fake step failed, error 5"); }
    bool answers = true;
    std::atomic<int> held{70};
    std::atomic<int> reads{0};

private:
    std::mutex mutex;
    std::vector<int> written;
};

struct Rig
{
    FakeTransport *transport = nullptr;
    std::unique_ptr<galleon::StreamDeck> deck;
    FakeMedia media;
    std::unique_ptr<PagesController> pages;
    FakeScreen screen;
    std::unique_ptr<MonitorBrightnessLink> link;

    Rig()
    {
        auto fake = std::make_unique<FakeTransport>();
        transport = fake.get();
        deck = std::make_unique<galleon::StreamDeck>(std::move(fake));
        QVERIFY(deck->open());
        pages = std::make_unique<PagesController>(deck.get(), &media, TileRenderer(QString()));
        link = std::make_unique<MonitorBrightnessLink>(*pages, screen, 150);
        pages->setDialActionSettings({.volume = true, .right = RightDialMode::Brightness, .monitor = true});
    }

    // The right dial turned by `steps` notches, as the device reports it.
    void turn(int steps)
    {
        QTest::qWait(350); // a step right after a press is the click's release: let it pass
        const std::vector<std::uint8_t> report = {0x01, 0x03, 0x03, 0x00, 0x01, 0x00, static_cast<std::uint8_t>(steps)};
        transport->pendingReads.push_back(report);
        QTRY_VERIFY_WITH_TIMEOUT(transport->pendingReads.empty(), 2000);
        QTest::qWait(30);
    }
};

} // namespace

class TestMonitorBrightness : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void theValuesOfTheScreenAreConvertedToPercentAndBackWithItsOwnMaximum()
    {
        QCOMPARE(percentOfRaw(50, 100), 50);
        QCOMPARE(percentOfRaw(15, 30), 50); // a screen whose maximum is not 100
        QCOMPARE(percentOfRaw(7, 255), 3);   // rounded to the nearest
        QCOMPARE(percentOfRaw(500, 100), 100); // a value above the maximum is held at it
        QCOMPARE(percentOfRaw(-4, 100), 0);
        QVERIFY(!percentOfRaw(10, 0).has_value()); // a maximum of 0 is not a screen that answered
        QCOMPARE(rawOfPercent(50, 30), 15);
        QCOMPARE(rawOfPercent(100, 255), 255);
        QCOMPARE(rawOfPercent(250, 100), 100);
        QVERIFY(!rawOfPercent(50, -1).has_value());
    }

    void aRangeThatDoesNotStartAtZeroIsConvertedWithItsOwnMinimum()
    {
        QCOMPARE(percentOfRange(100, 0, 100), 100); // the screen that was measured
        QCOMPARE(percentOfRange(30, 20, 60), 25);
        QCOMPARE(percentOfRange(10, 20, 60), 0); // under the minimum is held at it
        QVERIFY(!percentOfRange(5, 40, 40).has_value()); // an empty range is not a screen that answered
        QCOMPARE(rawOfPercentInRange(50, 20, 60), 40);
        QCOMPARE(rawOfPercentInRange(0, 20, 60), 20);
        QCOMPARE(rawOfPercentInRange(100, 20, 60), 60);
        QVERIFY(!rawOfPercentInRange(50, 60, 20).has_value());
    }

    void theWriteMeasurementTriesThreeValuesAwayFromTheCurrentOneAndNeverOutsideTheRange()
    {
        QCOMPARE(writeProbeValues(100, 0, 100), (std::vector<int>{90, 80, 70})); // the screen that was measured: under the current value
        QCOMPARE(writeProbeValues(20, 0, 100), (std::vector<int>{30, 40, 50})); // no room under: over it
        QCOMPARE(writeProbeValues(50, 0, 100), (std::vector<int>{40, 30, 20}));
        QCOMPARE(writeProbeValues(0, 0, 100), (std::vector<int>{10, 20, 30}));
        QCOMPARE(writeProbeValues(5, 0, 5), (std::vector<int>{4, 3, 2})); // a small range with room under
        QVERIFY(writeProbeValues(1, 0, 3).empty());   // a range too small for three steps on either side
        QVERIFY(writeProbeValues(50, 60, 20).empty()); // an empty range
        QVERIFY(writeProbeValues(150, 0, 100).empty()); // a value outside the range is not trusted
        for (const int value : writeProbeValues(1, 0, 3))
            QVERIFY(value >= 0 && value <= 3);
    }

    void theWriteMeasurementTextSaysWhetherTheOriginalValueIsBack()
    {
        MonitorWriteProbe probe;
        probe.platform = QStringLiteral("Test system");
        probe.original = 100;
        probe.minimum = 0;
        probe.maximum = 100;
        probe.steps.push_back({.written = 90, .accepted = true, .writeMilliseconds = 180, .readBack = 90, .readMilliseconds = 60});
        probe.restore = {.written = 100, .accepted = true, .writeMilliseconds = 170, .readBack = 100, .readMilliseconds = 61};
        probe.restored = true;
        QString text = formatWriteProbe(probe);
        QVERIFY(text.contains(QStringLiteral("Write 1: wrote 90: accepted in 180 ms, read back 90 in 60 ms")));
        QVERIFY(text.contains(QStringLiteral("The original value 100 is held again: yes")));
        probe.restored = false;
        probe.steps.front().accepted = false;
        text = formatWriteProbe(probe);
        QVERIFY(text.contains(QStringLiteral("REFUSED")));
        QVERIFY(text.contains(QStringLiteral("NO, set the brightness back")));
        MonitorWriteProbe none;
        none.problem = QStringLiteral("No backend.");
        QVERIFY(formatWriteProbe(none).contains(QStringLiteral("Result: No backend.")));
    }

    void theMeasurementTextGivesTheRangeThePercentAndTheDurationOfAScreenThatAnswered()
    {
        MonitorProbeResult result;
        result.platform = QStringLiteral("Test system");
        MonitorProbeEntry entry;
        entry.description = QStringLiteral("Generic PnP Monitor");
        entry.primary = true;
        entry.brightnessSupported = true;
        entry.minimum = 0;
        entry.current = 30;
        entry.maximum = 60;
        entry.readMilliseconds = 120;
        result.monitors.push_back(entry);
        const QString text = formatProbe(result);
        QVERIFY(text.contains(QStringLiteral("Generic PnP Monitor [main screen]")));
        QVERIFY(text.contains(QStringLiteral("minimum 0, current 30, maximum 60 (50 % of its range)")));
        QVERIFY(text.contains(QStringLiteral("The read took 120 ms")));
        QVERIFY(text.contains(QStringLiteral("nothing was written")));
    }

    void theMeasurementTextSaysWhyAScreenDidNotAnswerAndNeverInventsALevel()
    {
        MonitorProbeResult result;
        result.platform = QStringLiteral("Test system");
        MonitorProbeEntry entry;
        entry.note = QStringLiteral("The monitor does not give its brightness (error 5).");
        result.monitors.push_back(entry);
        const QString text = formatProbe(result);
        QVERIFY(text.contains(QStringLiteral("Answered: no")));
        QVERIFY(text.contains(QStringLiteral("(no name)")));
        QVERIFY(text.contains(QStringLiteral("error 5")));
        QVERIFY(!text.contains(QStringLiteral("% of its range")));
        MonitorProbeResult none;
        none.problem = QStringLiteral("No backend.");
        QVERIFY(formatProbe(none).contains(QStringLiteral("Result: No backend.")));
    }

    void aScreenThatAnswersIsReadOnceAtTheFirstTurnAndFollowsTheDialAtOnceAndIsLeftAtItsLastLevel()
    {
        Rig rig;
        QVERIFY(!rig.pages->monitorTakesPart());
        QSignalSpy chosen(rig.pages.get(), &PagesController::monitorBrightnessChosen);
        rig.turn(-1); // the first notch asks for the level (a read, never a write)
        QTRY_VERIFY_WITH_TIMEOUT(rig.screen.reads == 1, 2000);
        QTRY_VERIFY_WITH_TIMEOUT(rig.pages->monitorTakesPart(), 2000);
        rig.turn(-1);
        rig.turn(-1); // a turn of several notches
        QTRY_VERIFY_WITH_TIMEOUT(!rig.screen.writes().empty(), 2000); // the screen followed, without waiting for the dial to rest
        QVERIFY(!chosen.isEmpty());
        QTRY_COMPARE_WITH_TIMEOUT(rig.screen.held.load(), chosen.last().at(0).toInt(), 3000); // and it is left at the last level the dial chose
        QCOMPARE(rig.screen.reads.load(), 1);
    }

    void aFastTurnIsFewerWritesThanNotchesButTheLastLevelAlwaysGoesAndNoLevelIsWrittenTwiceInARow()
    {
        Rig rig;
        rig.turn(-1);
        QTRY_VERIFY_WITH_TIMEOUT(rig.pages->monitorTakesPart(), 2000);
        const int firstWrites = static_cast<int>(rig.screen.writes().size());
        for (int level = 60; level >= 20; level -= 2) // 21 notches, one every 10 ms
        {
            Q_EMIT rig.pages->monitorBrightnessChosen(level);
            QTest::qWait(10);
        }
        QTRY_COMPARE_WITH_TIMEOUT(rig.screen.held.load(), 20, 3000);
        const std::vector<int> writes = rig.screen.writes();
        QVERIFY(static_cast<int>(writes.size()) - firstWrites < 21); // the notches in between were dropped
        QCOMPARE(writes.back(), 20);
        for (std::size_t i = 1; i < writes.size(); ++i)
            QVERIFY(writes[i] != writes[i - 1]);
    }

    void theScreenFollowsTheDialWhenTheModuleAndTheKeyboardAreTickedToo()
    {
        Rig rig;
        rig.pages->setDialActionSettings({.volume = true, .right = RightDialMode::Brightness, .monitor = true, .module = true, .rgb = true});
        rig.turn(-1);
        QTRY_VERIFY_WITH_TIMEOUT(rig.screen.reads == 1, 2000);
        rig.turn(-1);
        rig.turn(-1);
        rig.turn(-1);
        QTRY_VERIFY_WITH_TIMEOUT(!rig.screen.writes().empty(), 3000);
    }

    void theTraceSaysWhatTheLinkAskedReadAndWroteWithoutAnythingAboutKeys()
    {
        Rig rig;
        QStringList lines;
        rig.link->setTrace([&lines](const QString &line) { lines.append(line); });
        rig.turn(-1);
        QTRY_VERIFY_WITH_TIMEOUT(rig.pages->monitorTakesPart(), 2000);
        rig.turn(-1);
        rig.turn(-1); // the first notch aligns on the level the screen holds, the next ones change it
        QTRY_VERIFY_WITH_TIMEOUT(!rig.screen.writes().empty(), 2000);
        const QString all = lines.join(QLatin1Char('\n'));
        QVERIFY(all.contains(QStringLiteral("main screen backend: fake screen")));
        QVERIFY(all.contains(QStringLiteral("right dial: brightness mode, -1 notch(es): main screen ticked=")));
        QVERIFY(all.contains(QStringLiteral("asked for the level of the main screen")));
        QVERIFY(all.contains(QStringLiteral("read: 70 %")));
        QVERIFY(all.contains(QStringLiteral("the dial chose")));
        QVERIFY(all.contains(QStringLiteral("accepted in")));
        QVERIFY2(!all.contains(QStringLiteral("%%")), "a percent sign is written once, not doubled"); // QString::arg does not turn %% into %
    }

    void theRecordGivesTheReasonWhyTheScreenDidNotAnswer()
    {
        Rig rig;
        rig.screen.answers = false;
        QStringList lines;
        rig.link->setTrace([&lines](const QString &line) { lines.append(line); });
        rig.turn(-1);
        QTRY_VERIFY_WITH_TIMEOUT(rig.screen.reads == 1, 2000);
        QTRY_VERIFY_WITH_TIMEOUT(lines.join(QLatin1Char('\n')).contains(QStringLiteral("read: no answer")), 2000);
        QVERIFY(lines.join(QLatin1Char('\n')).contains(QStringLiteral("fake step failed, error 5")));
    }

    void aScreenThatDidNotAnswerIsAskedAgainAtALaterTurnAndThenFollowsTheDial()
    {
        Rig rig;
        rig.pages->setMonitorRetryMs(1000); // each turn of the rig waits 350 ms by itself
        rig.screen.answers = false;
        rig.turn(-1);
        QTRY_VERIFY_WITH_TIMEOUT(rig.screen.reads == 1, 2000);
        QTest::qWait(100);
        rig.turn(-1); // before the interval: not asked again
        QCOMPARE(rig.screen.reads.load(), 1);
        rig.screen.answers = true;
        QTest::qWait(1100);
        rig.turn(-1); // after it: asked again, and the screen answers
        QTRY_VERIFY_WITH_TIMEOUT(rig.screen.reads == 2, 2000);
        QTRY_VERIFY_WITH_TIMEOUT(rig.pages->monitorTakesPart(), 2000);
        rig.turn(-1);
        rig.turn(-1);
        QTRY_VERIFY_WITH_TIMEOUT(!rig.screen.writes().empty(), 3000);
    }

    void aScreenThatDoesNotAnswerStaysUnavailableAndIsNeverWritten()
    {
        Rig rig;
        rig.screen.answers = false;
        rig.turn(-1);
        QTRY_VERIFY_WITH_TIMEOUT(rig.screen.reads == 1, 2000);
        QTest::qWait(100);
        rig.turn(-1);
        rig.turn(-1);
        QTest::qWait(900);
        QVERIFY(!rig.pages->monitorTakesPart());
        QVERIFY(rig.screen.writes().empty());
        QCOMPARE(rig.screen.reads.load(), 1); // not asked again at every notch
    }
};

QTEST_MAIN(TestMonitorBrightness)
#include "test_monitorbrightness.moc"
