// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

// The read-only measurement of the screens' brightness on Windows: the Monitor Configuration API (dxva2), documented by Microsoft
// (GetPhysicalMonitorsFromHMONITOR, GetMonitorCapabilities, GetMonitorBrightness). Nothing is written (no SetMonitorBrightness), and what the system answers
// is bounded: at most MaxProbedMonitors, descriptions cut to MaxProbeTextLength.
#include "MonitorProbe.h"

#include <QElapsedTimer>
#include <QSysInfo>

#include <windows.h>
#include <highlevelmonitorconfigurationapi.h>
#include <physicalmonitorenumerationapi.h>

#include <vector>

namespace galleond {
namespace {

struct LogicalMonitor
{
    HMONITOR handle = nullptr;
    bool primary = false;
};

BOOL CALLBACK collectMonitor(HMONITOR monitor, HDC /*context*/, LPRECT /*area*/, LPARAM data)
{
    auto *found = reinterpret_cast<std::vector<LogicalMonitor> *>(data); // NOLINT(cppcoreguidelines-pro-type-reinterpret-cast) -- the Win32 callback's own parameter
    if (found->size() >= static_cast<std::size_t>(MaxProbedMonitors))
        return FALSE;
    MONITORINFO info{};
    info.cbSize = sizeof(info);
    const bool primary = GetMonitorInfoW(monitor, &info) != FALSE && (info.dwFlags & MONITORINFOF_PRIMARY) != 0;
    found->push_back({monitor, primary});
    return TRUE;
}

MonitorProbeEntry measure(const PHYSICAL_MONITOR &physical, bool primary)
{
    MonitorProbeEntry entry;
    entry.primary = primary;
    // The description is a fixed array that the system fills: take at most its length, then cut it.
    const std::size_t length = wcsnlen(physical.szPhysicalMonitorDescription, sizeof(physical.szPhysicalMonitorDescription) / sizeof(wchar_t));
    entry.description = QString::fromWCharArray(physical.szPhysicalMonitorDescription, static_cast<qsizetype>(length)).left(MaxProbeTextLength);
    DWORD capabilities = 0;
    DWORD colourTemperatures = 0;
    if (GetMonitorCapabilities(physical.hPhysicalMonitor, &capabilities, &colourTemperatures) == FALSE) {
        entry.note = QStringLiteral("The monitor does not answer the request for its capabilities (error %1).").arg(GetLastError());
        return entry;
    }
    entry.brightnessSupported = (capabilities & MC_CAPS_BRIGHTNESS) != 0;
    DWORD minimum = 0;
    DWORD current = 0;
    DWORD maximum = 0;
    QElapsedTimer clock;
    clock.start();
    const BOOL answered = GetMonitorBrightness(physical.hPhysicalMonitor, &minimum, &current, &maximum);
    entry.readMilliseconds = static_cast<int>(clock.elapsed());
    if (answered == FALSE) {
        entry.note = QStringLiteral("The monitor does not give its brightness (error %1).").arg(GetLastError());
        return entry;
    }
    entry.minimum = static_cast<int>(minimum);
    entry.current = static_cast<int>(current);
    entry.maximum = static_cast<int>(maximum);
    return entry;
}

} // namespace

MonitorProbeResult probeMonitors()
{
    MonitorProbeResult result;
    result.platform = QSysInfo::prettyProductName();
    std::vector<LogicalMonitor> logical;
    EnumDisplayMonitors(nullptr, nullptr, collectMonitor, reinterpret_cast<LPARAM>(&logical)); // NOLINT(cppcoreguidelines-pro-type-reinterpret-cast) -- the Win32 callback's own parameter
    if (logical.empty()) {
        result.problem = QStringLiteral("The system lists no display.");
        return result;
    }
    for (const LogicalMonitor &monitor : logical) {
        DWORD count = 0;
        if (GetNumberOfPhysicalMonitorsFromHMONITOR(monitor.handle, &count) == FALSE || count == 0) {
            MonitorProbeEntry entry;
            entry.primary = monitor.primary;
            entry.note = QStringLiteral("The system gives no physical monitor for this display (error %1).").arg(GetLastError());
            result.monitors.push_back(entry);
            continue;
        }
        count = std::min<DWORD>(count, static_cast<DWORD>(MaxProbedMonitors));
        std::vector<PHYSICAL_MONITOR> physical(count);
        if (GetPhysicalMonitorsFromHMONITOR(monitor.handle, count, physical.data()) == FALSE) {
            MonitorProbeEntry entry;
            entry.primary = monitor.primary;
            entry.note = QStringLiteral("The physical monitors could not be listed (error %1).").arg(GetLastError());
            result.monitors.push_back(entry);
            continue;
        }
        for (const PHYSICAL_MONITOR &one : physical) {
            if (result.monitors.size() < static_cast<std::size_t>(MaxProbedMonitors))
                result.monitors.push_back(measure(one, monitor.primary));
        }
        DestroyPhysicalMonitors(count, physical.data());
    }
    return result;
}

} // namespace galleond

// The measurement of a write (see MonitorProbe.h). The screen of the main display only; the original value is put back whatever happens.
namespace galleond {
namespace {

MonitorWriteStep writeAndReadBack(HANDLE monitor, int value)
{
    MonitorWriteStep step;
    step.written = value;
    QElapsedTimer clock;
    clock.start();
    step.accepted = SetMonitorBrightness(monitor, static_cast<DWORD>(value)) != FALSE;
    step.writeMilliseconds = static_cast<int>(clock.elapsed());
    DWORD minimum = 0;
    DWORD current = 0;
    DWORD maximum = 0;
    clock.restart();
    const BOOL answered = GetMonitorBrightness(monitor, &minimum, &current, &maximum);
    step.readMilliseconds = static_cast<int>(clock.elapsed());
    if (answered != FALSE)
        step.readBack = static_cast<int>(current);
    return step;
}

} // namespace

MonitorWriteProbe probeMonitorWrite()
{
    MonitorWriteProbe probe;
    probe.platform = QSysInfo::prettyProductName();
    const POINT origin{0, 0};
    const HMONITOR main = MonitorFromPoint(origin, MONITOR_DEFAULTTOPRIMARY);
    DWORD count = 0;
    if (main == nullptr || GetNumberOfPhysicalMonitorsFromHMONITOR(main, &count) == FALSE || count == 0) {
        probe.problem = QStringLiteral("The system gives no physical monitor for the main display (error %1): nothing was written.").arg(GetLastError());
        return probe;
    }
    count = std::min<DWORD>(count, static_cast<DWORD>(MaxProbedMonitors));
    std::vector<PHYSICAL_MONITOR> physical(count);
    if (GetPhysicalMonitorsFromHMONITOR(main, count, physical.data()) == FALSE) {
        probe.problem = QStringLiteral("The physical monitors could not be listed (error %1): nothing was written.").arg(GetLastError());
        return probe;
    }
    const HANDLE monitor = physical.front().hPhysicalMonitor;
    DWORD minimum = 0;
    DWORD current = 0;
    DWORD maximum = 0;
    if (GetMonitorBrightness(monitor, &minimum, &current, &maximum) == FALSE) {
        probe.problem = QStringLiteral("The main screen does not give its brightness (error %1): nothing was written.").arg(GetLastError());
    } else {
        probe.original = static_cast<int>(current);
        probe.minimum = static_cast<int>(minimum);
        probe.maximum = static_cast<int>(maximum);
        const std::vector<int> values = writeProbeValues(probe.original, probe.minimum, probe.maximum);
        if (values.empty()) {
            probe.problem = QStringLiteral("The range of the screen leaves no room for three distinct values: nothing was written.");
        } else {
            for (const int value : values)
                probe.steps.push_back(writeAndReadBack(monitor, value));
            probe.restore = writeAndReadBack(monitor, probe.original); // always, even if a write was refused
            probe.restored = probe.restore.readBack && *probe.restore.readBack == probe.original;
        }
    }
    DestroyPhysicalMonitors(count, physical.data());
    return probe;
}

} // namespace galleond
