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

// The measurement of a WRITE, for `galleond --measure-monitor-write`: the one thing the read cannot say is how long a write takes and whether the screen follows
// it. It writes three values in a row, each a step under the one the screen holds (or over it when there is no room under), reads the screen back after each, times
// every call, and puts the original value back in every case, even after a failure. The screen of the main display only. Run it only on purpose: it changes the
// brightness of the screen for a second or two, and some screens keep what they are given in their own memory (the original is restored for that reason).
struct MonitorWriteStep
{
    int written = -1;          // the value sent (the screen's own units)
    bool accepted = false;     // the system said the write was done
    int writeMilliseconds = -1;
    std::optional<int> readBack; // what the screen held right after, when it answered
    int readMilliseconds = -1;
};

struct MonitorWriteProbe
{
    QString platform;
    QString problem;           // set when nothing could be measured (no screen that answers, no room in its range, no backend)
    int original = -1;
    int minimum = -1;
    int maximum = -1;
    std::vector<MonitorWriteStep> steps;
    MonitorWriteStep restore;  // putting the original value back
    bool restored = false;     // the screen holds the original value again, read back
};

// The three values to try for a screen at `current` in [minimum, maximum]: steps of a tenth of the range (at least 1) away from the current value, under it if
// there is room, else over it. Empty when the range is too small for three distinct values. Pure.
[[nodiscard]] std::vector<int> writeProbeValues(int current, int minimum, int maximum);

[[nodiscard]] MonitorWriteProbe probeMonitorWrite();
[[nodiscard]] QString formatWriteProbe(const MonitorWriteProbe &probe);

} // namespace galleond
