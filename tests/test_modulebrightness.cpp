// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

// The brightness of the module chosen by the right dial, with a fake module: nothing is sent until a level is chosen, the level is sent again when the module comes
// back, and never during the night. Never opens real hardware.
#include "FakeTransport.h"
#include "ModuleBrightness.h"

#include <galleon/StreamDeck.h>

#include <QSignalSpy>
#include <QTest>

#include <memory>

using namespace galleond;

namespace {

// The brightness reports sent so far (report 3, 0x08, percent), in order.
std::vector<int> brightnesses(const FakeTransport &transport)
{
    std::vector<int> found;
    for (const auto &report : transport.featureReports) {
        if (report.size() > 2 && report[0] == 0x03 && report[1] == 0x08)
            found.push_back(report[2]);
    }
    return found;
}

struct Rig
{
    FakeTransport *transport = nullptr;
    std::unique_ptr<galleon::StreamDeck> deck;
    std::unique_ptr<ModuleBrightness> brightness;

    explicit Rig(bool openDeck = true)
    {
        auto fake = std::make_unique<FakeTransport>();
        transport = fake.get();
        deck = std::make_unique<galleon::StreamDeck>(std::move(fake));
        if (openDeck)
            QVERIFY(deck->open());
        brightness = std::make_unique<ModuleBrightness>(deck.get());
    }
};

} // namespace

class TestModuleBrightness : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void nothingIsSentUntilALevelIsChosen()
    {
        Rig rig;
        QCOMPARE(rig.brightness->level(), 100);
        QVERIFY(!rig.brightness->chosen());
        rig.brightness->reapply(); // the module came back, and the dial was never used: the module keeps what it has
        QVERIFY(brightnesses(*rig.transport).empty());
    }

    void aChosenLevelIsSentAndSaidAndClamped()
    {
        Rig rig;
        const QSignalSpy chosen(rig.brightness.get(), &ModuleBrightness::levelChosen);
        QVERIFY(rig.brightness->set(40));
        QCOMPARE(brightnesses(*rig.transport), (std::vector<int>{40}));
        QVERIFY(rig.brightness->set(250)); // outside the scale: clamped, never sent as is
        QVERIFY(rig.brightness->set(-5));
        QCOMPARE(brightnesses(*rig.transport), (std::vector<int>{40, 100, 0}));
        QCOMPARE(chosen.count(), 3); // said every time, the same level again too
    }

    void theChosenLevelIsSentAgainWhenTheModuleComesBack()
    {
        Rig rig(false); // not open yet
        QVERIFY(rig.brightness->set(30)); // nothing to send now, and no failure
        QVERIFY(brightnesses(*rig.transport).empty());
        QVERIFY(rig.deck->open());
        rig.brightness->reapply();
        QCOMPARE(brightnesses(*rig.transport), (std::vector<int>{30}));
    }

    void nothingIsSentDuringTheNightNotEvenWhenTheModuleComesBack()
    {
        Rig rig;
        QVERIFY(rig.brightness->set(30));
        rig.brightness->setNight(true);
        QVERIFY(rig.brightness->set(60)); // chosen in the night (a dial cannot be turned then, but the rule does not rely on it): remembered, not sent
        rig.brightness->reapply();
        QCOMPARE(brightnesses(*rig.transport), (std::vector<int>{30})); // the dark is not lit
        rig.brightness->setNight(false);
        rig.brightness->reapply();
        QCOMPARE(brightnesses(*rig.transport), (std::vector<int>{30, 60}));
    }
};

QTEST_GUILESS_MAIN(TestModuleBrightness)
#include "test_modulebrightness.moc"
