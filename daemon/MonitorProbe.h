// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QString>

#include <optional>
#include <vector>

namespace galleond {

// A read-only measurement of what the screens answer about their brightness (DDC/CI, VCP code 0x10), for `galleond --measure-monitor`. It exists because nothing
// about the main screen may be filled in without a measurement: many screens, cables, docks and adapters do not pass DDC/CI, and the screen of a laptop does
// not use it. It never writes to a screen and never opens the keyboard or the module.
struct MonitorProbeEntry
{
    QString description;                  // what the system calls the physical monitor (bounded)
    bool primary = false;                 // the one the person uses as main screen
    bool brightnessSupported = false;     // the capabilities of the monitor include the brightness
    std::optional<int> minimum;           // the three values of the screen's own range, when it answered
    std::optional<int> current;
    std::optional<int> maximum;
    int readMilliseconds = -1;            // how long the read took (a DDC/CI call is slow), -1 when it was not made
    QString note;                         // why it did not answer, in the system's own words or ours
};

struct MonitorProbeResult
{
    QString platform;                     // where the measurement was made
    QString problem;                      // set when nothing could be measured at all (no backend on this system)
    std::vector<MonitorProbeEntry> monitors;
};

// The most monitors and the longest text taken from the system: what it says is not trusted (AGENTS.md).
inline constexpr int MaxProbedMonitors = 16;
inline constexpr int MaxProbeTextLength = 128;

// The measurement itself: Windows asks the Monitor Configuration API (daemon/WindowsMonitorProbe.cpp); elsewhere no backend is built yet, and the answer says so.
[[nodiscard]] MonitorProbeResult probeMonitors();

// The text the person copies back: one block per monitor, with the level as a percentage of the screen's own range when it answered. Pure.
[[nodiscard]] QString formatProbe(const MonitorProbeResult &result);

} // namespace galleond
