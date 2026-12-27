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
        link = std::make_unique<MonitorBrightnessLink>(*pages, screen, 700);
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

    void aScreenThatAnswersIsReadOnceAtTheFirstTurnAndWrittenOnceAfterTheDialRests()
    {
        Rig rig;
        QVERIFY(!rig.pages->monitorTakesPart());
        rig.turn(-1); // the first notch asks for the level (a read, never a write)
        QTRY_VERIFY_WITH_TIMEOUT(rig.screen.reads == 1, 2000);
        QTRY_VERIFY_WITH_TIMEOUT(rig.pages->monitorTakesPart(), 2000);
        rig.turn(-1);
        rig.turn(-1); // a turn of several notches
        QVERIFY(rig.screen.writes().empty()); // not yet: the dial has not rested
        QTRY_COMPARE_WITH_TIMEOUT(rig.screen.writes().size(), static_cast<std::size_t>(1), 3000);
        QCOMPARE(rig.screen.reads.load(), 1);
        QTest::qWait(900);
        QCOMPARE(rig.screen.writes().size(), static_cast<std::size_t>(1)); // one write for the whole turn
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
