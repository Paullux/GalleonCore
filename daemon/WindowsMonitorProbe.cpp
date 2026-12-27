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
