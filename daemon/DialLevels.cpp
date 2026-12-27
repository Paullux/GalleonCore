// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

#include "DialLevels.h"

#include <algorithm>
#include <cstdlib>

namespace galleond {

namespace {

constexpr int clampLevel(long long level)
{
    return static_cast<int>(std::clamp<long long>(level, 0, DialLevelMax));
}

constexpr int clampBrightness(long long level)
{
    return static_cast<int>(std::clamp<long long>(level, DialBrightnessFloor, DialLevelMax));
}

} // namespace

BrightnessState moduleOnlyBrightness()
{
    BrightnessState state;
    for (LevelTarget &target : state.targets)
        target.level = DialLevelMax;
    state.targets.at(static_cast<std::size_t>(BrightnessTarget::MainMonitor)).available = false;
    state.targets.at(static_cast<std::size_t>(BrightnessTarget::Rgb)).available = false;
    return state;
}

bool takesPart(const LevelTarget &target)
{
    return target.selected && target.available;
}

std::optional<int> lowestLevel(const BrightnessState &state)
{
    std::optional<int> lowest;
    for (const LevelTarget &target : state.targets) {
        if (takesPart(target) && (!lowest || target.level < *lowest))
            lowest = target.level;
    }
    return lowest;
}

std::optional<int> sharedLevel(const BrightnessState &state)
{
    if (!state.aligned)
        return std::nullopt;
    return lowestLevel(state); // aligned targets share one level, so the lowest is that level
}

BrightnessState withSelection(BrightnessState state, BrightnessTarget target, bool selected)
{
    LevelTarget &entry = state.targets.at(static_cast<std::size_t>(target));
    if (entry.selected != selected) {
        entry.selected = selected;
        state.aligned = false;
    }
    return state;
}

BrightnessState withLevel(BrightnessState state, BrightnessTarget target, int level)
{
    LevelTarget &entry = state.targets.at(static_cast<std::size_t>(target));
    const int clamped = clampLevel(level);
    if (entry.level != clamped) {
        entry.level = clamped;
        state.aligned = false;
    }
    return state;
}

int percentOfKeyboardBrightness(int keyboardValue)
{
    const long long tenths = (static_cast<long long>(std::clamp(keyboardValue, 0, 1000)) + 50) / 100; // the nearest step of 100
    return clampLevel(tenths * 10);
}

int keyboardBrightnessOfPercent(int percent)
{
    return std::clamp(percent, 0, DialLevelMax) / 10 * 100;
}

BrightnessState withAvailability(BrightnessState state, BrightnessTarget target, bool available)
{
    LevelTarget &entry = state.targets.at(static_cast<std::size_t>(target));
    if (entry.available != available) {
        entry.available = available;
        state.aligned = false;
    }
    return state;
}

BrightnessState turnBrightness(BrightnessState state, int notches)
{
    if (notches == 0 || !lowestLevel(state))
        return state;
    const auto apply = [&state](int level) {
        for (LevelTarget &target : state.targets) {
            if (takesPart(target))
                target.level = level;
        }
    };
    const int direction = notches > 0 ? 1 : -1;
    // A very large count (a burst of events) cannot do more than cross the scale: cap it so that the loop is short and the arithmetic cannot overflow.
    const int count = static_cast<int>(std::min<long long>(std::llabs(static_cast<long long>(notches)), 2LL * DialLevelMax));
    for (int i = 0; i < count; ++i) {
        const std::optional<int> lowest = lowestLevel(state);
        if (!lowest)
            break; // nothing takes part
        if (!state.aligned) {
            apply(clampBrightness(*lowest)); // the first notch only aligns
            state.aligned = true;
            continue;
        }
        apply(clampBrightness(static_cast<long long>(*lowest) + static_cast<long long>(direction) * DialBrightnessStep));
    }
    return state;
}

int turnVolume(int level, int notches, int step)
{
    const long long moved = static_cast<long long>(std::clamp(level, 0, DialLevelMax)) + static_cast<long long>(notches) * std::max(step, 0);
    return clampLevel(moved);
}

} // namespace galleond
