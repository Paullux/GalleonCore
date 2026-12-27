// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <array>
#include <cstdint>
#include <optional>

namespace galleond {

// What a dial does to a level, as pure decisions (no device, no Qt): the right dial changes the brightness of several things together, the left one the volume.
// Levels are percentages, 0 to 100. Decided by the owner on 26 December 2026 (docs/design/dials-actions-without-press.md): the targets are chosen by
// checkboxes; at the first notch the chosen targets take the LOWEST of their levels (so that nothing jumps up in the eyes), then they move together by
// steps of 10 points. Nothing here is applied to a device yet.
inline constexpr int DialBrightnessStep = 10;
inline constexpr int DialVolumeStep = 2; // the step of the volume dial in the pages (`"step": 2`)
inline constexpr int DialLevelMax = 100;
// The lowest level the brightness dial reaches: a module or a screen turned fully dark by a dial looks broken (and the person cannot see what they do). Below
// it only the night mode or a setting of the device goes. Proposed by the project on 27 December 2026, to be confirmed by the owner.
inline constexpr int DialBrightnessFloor = 10;

enum class BrightnessTarget : std::uint8_t { MainMonitor, Module, Rgb };
inline constexpr int BrightnessTargetCount = 3;

struct LevelTarget
{
    bool selected = false;  // the person ticked it
    bool available = true;  // the device answers (a monitor without DDC/CI, or RGB under its 24-hour curve, does not)
    int level = 0;          // what it shows now, 0 to 100

    friend bool operator==(const LevelTarget &, const LevelTarget &) = default;
};

struct BrightnessState
{
    std::array<LevelTarget, BrightnessTargetCount> targets{};
    bool aligned = false; // the chosen targets already share one level

    friend bool operator==(const BrightnessState &, const BrightnessState &) = default;
};

// The state the daemon starts with: every level full, nothing ticked, and only the module available: the keyboard lighting takes part once its level is known and
// the 24-hour curve is not in charge (the daemon says so), the main screen is not applied yet so it never takes part. Pure.
[[nodiscard]] BrightnessState moduleOnlyBrightness();

// Whether a target takes part in the dial: ticked and available. Pure.
[[nodiscard]] bool takesPart(const LevelTarget &target);
// The lowest level among the targets that take part; nothing when none does. Pure.
[[nodiscard]] std::optional<int> lowestLevel(const BrightnessState &state);
// The level the targets share, when they take part and are aligned; nothing otherwise. Pure.
[[nodiscard]] std::optional<int> sharedLevel(const BrightnessState &state);

// Ticks or unticks one target: the targets are no longer aligned (the next notch aligns them again). Pure.
[[nodiscard]] BrightnessState withSelection(BrightnessState state, BrightnessTarget target, bool selected);
// A device that reports a level of its own (the keyboard, read back; a Web Hub change): the new level, and the targets are no longer aligned when it is not the one
// held (the next notch aligns them again). A level outside 0..100 is clamped. Pure.
[[nodiscard]] BrightnessState withLevel(BrightnessState state, BrightnessTarget target, int level);
// A device that answers or stops answering: not aligned any more when what takes part changed. Pure.
[[nodiscard]] BrightnessState withAvailability(BrightnessState state, BrightnessTarget target, bool available);

// `notches` turns of the right dial (positive: clockwise, negative: the other way); 0 or no target taking part changes nothing. The first notch since the
// selection changed only aligns the targets on their lowest level (it does not step); each following notch moves the shared level by DialBrightnessStep,
// kept between DialBrightnessFloor and 100 (the alignment too: a target under the floor is raised to it). Only the targets that take part change. Pure.
[[nodiscard]] BrightnessState turnBrightness(BrightnessState state, int notches);

// The keyboard counts its brightness in steps of 100 from 0 to 1000 (KeyboardController::acceptedBrightness) and the dial in percent: the nearest tenth of the
// scale, and back. Whatever the keyboard holds (it may have been set elsewhere to a value that is not a step) gives a level the dial can use, and a level of the
// dial gives a value the keyboard accepts. Pure.
[[nodiscard]] int percentOfKeyboardBrightness(int keyboardValue);
[[nodiscard]] int keyboardBrightnessOfPercent(int percent);

// The volume after `notches` turns of the left dial, `step` points each, kept between 0 and 100. Pure.
[[nodiscard]] int turnVolume(int level, int notches, int step = DialVolumeStep);

} // namespace galleond
