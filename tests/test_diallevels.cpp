// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

// What a dial does to a level: the right dial changes the brightness of the ticked targets together (the first notch aligns them on their lowest level,
// then steps of 10 points), the left one the volume. Pure decisions, tested without any device.
#include "DialLevels.h"

#include <QTest>

#include <climits>

using namespace galleond;

namespace {

// The example of the owner's mockup: the monitor at 80 %, the module at 50 %, the keyboard lighting at 20 %, all three ticked.
BrightnessState allThree()
{
    BrightnessState state;
    state.targets[0] = {.selected = true, .available = true, .level = 80};
    state.targets[1] = {.selected = true, .available = true, .level = 50};
    state.targets[2] = {.selected = true, .available = true, .level = 20};
    return state;
}

int level(const BrightnessState &state, BrightnessTarget target)
{
    return state.targets.at(static_cast<std::size_t>(target)).level;
}

} // namespace

class TestDialLevels : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void theFirstNotchAlignsTheTargetsOnTheirLowestLevelWithoutStepping()
    {
        const BrightnessState turned = turnBrightness(allThree(), 1);
        QCOMPARE(level(turned, BrightnessTarget::MainMonitor), 20);
        QCOMPARE(level(turned, BrightnessTarget::Module), 20);
        QCOMPARE(level(turned, BrightnessTarget::Rgb), 20);
        QVERIFY(turned.aligned);
        QCOMPARE(sharedLevel(turned), std::optional<int>(20));
    }

    void theFirstNotchAlignsWhicheverWayTheDialTurns()
    {
        const BrightnessState turned = turnBrightness(allThree(), -1);
        QCOMPARE(level(turned, BrightnessTarget::MainMonitor), 20);
        QCOMPARE(level(turned, BrightnessTarget::Rgb), 20);
    }

    void thenTheTargetsMoveTogetherByTenPoints()
    {
        BrightnessState state = turnBrightness(allThree(), 1); // aligned at 20
        state = turnBrightness(state, 1);
        QCOMPARE(sharedLevel(state), std::optional<int>(30));
        state = turnBrightness(state, -2);
        QCOMPARE(sharedLevel(state), std::optional<int>(10));
        QCOMPARE(level(state, BrightnessTarget::MainMonitor), 10);
        QCOMPARE(level(state, BrightnessTarget::Module), 10);
        QCOMPARE(level(state, BrightnessTarget::Rgb), 10);
    }

    void severalNotchesAtOnceAlignThenStep()
    {
        const BrightnessState turned = turnBrightness(allThree(), 3); // align (20), then +10, +10
        QCOMPARE(sharedLevel(turned), std::optional<int>(40));
    }

    void theLevelStaysBetweenTheFloorAndAHundred()
    {
        const BrightnessState state = turnBrightness(allThree(), 1);
        QCOMPARE(sharedLevel(turnBrightness(state, 50)), std::optional<int>(100));
        QCOMPARE(sharedLevel(turnBrightness(state, -50)), std::optional<int>(DialBrightnessFloor)); // the dial never turns a device fully dark
        QCOMPARE(sharedLevel(turnBrightness(state, INT_MAX)), std::optional<int>(100)); // a burst of events cannot overflow
        QCOMPARE(sharedLevel(turnBrightness(state, INT_MIN)), std::optional<int>(DialBrightnessFloor));
    }

    void theDaemonStartsWithOnlyTheModuleAvailableAtFullLevel()
    {
        const BrightnessState state = moduleOnlyBrightness();
        for (const LevelTarget &target : state.targets) {
            QCOMPARE(target.level, 100);
            QVERIFY(!target.selected);
        }
        QVERIFY(state.targets.at(static_cast<std::size_t>(BrightnessTarget::Module)).available);
        QVERIFY(!state.targets.at(static_cast<std::size_t>(BrightnessTarget::MainMonitor)).available); // not applied yet: it never takes part
        QVERIFY(!state.targets.at(static_cast<std::size_t>(BrightnessTarget::Rgb)).available);
    }

    void aLevelReportedByADeviceBreaksTheAlignmentOnlyWhenItIsNotTheOneHeld()
    {
        const BrightnessState aligned = turnBrightness(allThree(), 1);
        QVERIFY(aligned.aligned);
        QVERIFY(withLevel(aligned, BrightnessTarget::Rgb, sharedLevel(aligned).value_or(-1)).aligned); // the same level: nothing happened
        const BrightnessState changed = withLevel(aligned, BrightnessTarget::Rgb, 70); // changed elsewhere (the Web Hub)
        QVERIFY(!changed.aligned);
        QCOMPARE(changed.targets.at(static_cast<std::size_t>(BrightnessTarget::Rgb)).level, 70);
        QCOMPARE(withLevel(aligned, BrightnessTarget::Rgb, 500).targets.at(static_cast<std::size_t>(BrightnessTarget::Rgb)).level, 100); // clamped
    }

    void theKeyboardCountsInStepsOfAHundredAndTheDialInPercent()
    {
        QCOMPARE(percentOfKeyboardBrightness(0), 0);
        QCOMPARE(percentOfKeyboardBrightness(1000), 100);
        QCOMPARE(percentOfKeyboardBrightness(300), 30);
        QCOMPARE(percentOfKeyboardBrightness(249), 20); // a value that is not a step (set elsewhere): the nearest tenth
        QCOMPARE(percentOfKeyboardBrightness(250), 30);
        QCOMPARE(percentOfKeyboardBrightness(-40), 0);
        QCOMPARE(percentOfKeyboardBrightness(INT_MAX), 100);
        QCOMPARE(keyboardBrightnessOfPercent(30), 300);
        QCOMPARE(keyboardBrightnessOfPercent(35), 300); // never a value the keyboard would refuse
        QCOMPARE(keyboardBrightnessOfPercent(100), 1000);
        QCOMPARE(keyboardBrightnessOfPercent(250), 1000);
        QCOMPARE(keyboardBrightnessOfPercent(-5), 0);
    }

    void aTargetUnderTheFloorIsRaisedToItAtTheFirstNotch()
    {
        BrightnessState state = allThree();
        state.targets.at(static_cast<std::size_t>(BrightnessTarget::Rgb)).level = 0; // a keyboard that was left dark
        QCOMPARE(sharedLevel(turnBrightness(state, 1)), std::optional<int>(DialBrightnessFloor));
    }

    void aTargetThatIsNotTickedOrNotAvailableIsLeftAlone()
    {
        BrightnessState state = allThree();
        state = withSelection(state, BrightnessTarget::Rgb, false);                // not ticked
        state = withAvailability(state, BrightnessTarget::MainMonitor, false);     // no DDC/CI
        const BrightnessState turned = turnBrightness(state, 3);
        QCOMPARE(level(turned, BrightnessTarget::Module), 70); // only the module takes part: 50, aligned on itself, then +10 +10
        QCOMPARE(level(turned, BrightnessTarget::MainMonitor), 80);
        QCOMPARE(level(turned, BrightnessTarget::Rgb), 20);
    }

    void theLowestLevelIsThatOfTheTargetsTakingPartOnly()
    {
        BrightnessState state = allThree();
        state = withSelection(state, BrightnessTarget::Rgb, false); // the 20 % one is out of it
        QCOMPARE(lowestLevel(state), std::optional<int>(50));
        QCOMPARE(sharedLevel(turnBrightness(state, 1)), std::optional<int>(50));
    }

    void changingTheSelectionAlignsAgainAtTheNextNotch()
    {
        BrightnessState state = turnBrightness(allThree(), 3); // all at 40
        state = withSelection(state, BrightnessTarget::Rgb, false);
        QVERIFY(!state.aligned);
        state.targets[1].level = 30; // the module was changed elsewhere
        const BrightnessState turned = turnBrightness(state, 1);
        QCOMPARE(level(turned, BrightnessTarget::MainMonitor), 30); // the next notch aligns on the lowest again, no step
        QCOMPARE(level(turned, BrightnessTarget::Module), 30);
        QCOMPARE(level(turned, BrightnessTarget::Rgb), 40);         // out of it
    }

    void anAvailabilityThatDoesNotChangeKeepsTheAlignment()
    {
        const BrightnessState aligned = turnBrightness(allThree(), 1);
        QVERIFY(withAvailability(aligned, BrightnessTarget::Rgb, true).aligned);
        QVERIFY(!withAvailability(aligned, BrightnessTarget::Rgb, false).aligned);
        QVERIFY(withSelection(aligned, BrightnessTarget::Rgb, true).aligned);
    }

    void withNothingTakingPartNothingChanges()
    {
        BrightnessState none = allThree();
        for (auto &target : none.targets)
            target.selected = false;
        QCOMPARE(turnBrightness(none, 5), none);
        QVERIFY(!lowestLevel(none).has_value());
        QVERIFY(!sharedLevel(none).has_value());
        QCOMPARE(turnBrightness(allThree(), 0), allThree());
    }

    void theVolumeMovesByItsStepAndStaysInTheScale()
    {
        QCOMPARE(turnVolume(45, 1), 47);
        QCOMPARE(turnVolume(45, -3), 39);
        QCOMPARE(turnVolume(99, 5), 100);
        QCOMPARE(turnVolume(1, -5), 0);
        QCOMPARE(turnVolume(45, INT_MAX), 100);
        QCOMPARE(turnVolume(45, INT_MIN), 0);
        QCOMPARE(turnVolume(45, 2, 10), 65);
        QCOMPARE(turnVolume(45, 2, -10), 45); // a negative step is no step
        QCOMPARE(turnVolume(500, 0), 100);    // an out-of-range level is brought back into the scale
    }
};

QTEST_APPLESS_MAIN(TestDialLevels)
#include "test_diallevels.moc"
