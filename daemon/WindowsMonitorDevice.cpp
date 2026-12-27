// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

// The main screen's brightness on Windows: the Monitor Configuration API (dxva2), documented by Microsoft (GetPhysicalMonitorsFromHMONITOR, GetMonitorBrightness,
// SetMonitorBrightness). The owner's screen was measured with `galleond --measure-monitor` (a DisplayPort screen that answers, range 0 to 100, a read of 62 ms); the
// time of a write is not measured yet. The calls are slow and are only made from MonitorBrightnessLink's thread, never from the device loop. The monitor
// handles are asked for again at every call and released at once, so a screen that is unplugged is not left behind.
#include "MonitorBrightness.h"

#include <windows.h>
#include <highlevelmonitorconfigurationapi.h>
#include <physicalmonitorenumerationapi.h>

#include <vector>

namespace galleond {
namespace {

// The first physical monitor of the main display, held for one call.
class PhysicalMonitor
{
public:
    PhysicalMonitor()
    {
        const POINT origin{0, 0};
        const HMONITOR main = MonitorFromPoint(origin, MONITOR_DEFAULTTOPRIMARY);
        DWORD count = 0;
        if (main == nullptr || GetNumberOfPhysicalMonitorsFromHMONITOR(main, &count) == FALSE || count == 0)
            return;
        m_monitors.resize(count);
        if (GetPhysicalMonitorsFromHMONITOR(main, count, m_monitors.data()) == FALSE)
            m_monitors.clear();
    }
    PhysicalMonitor(const PhysicalMonitor &) = delete;
    PhysicalMonitor &operator=(const PhysicalMonitor &) = delete;
    ~PhysicalMonitor()
    {
        if (!m_monitors.empty())
            DestroyPhysicalMonitors(static_cast<DWORD>(m_monitors.size()), m_monitors.data());
    }
    [[nodiscard]] HANDLE handle() const { return m_monitors.empty() ? nullptr : m_monitors.front().hPhysicalMonitor; }

private:
    std::vector<PHYSICAL_MONITOR> m_monitors;
};

class WindowsMonitorDevice final : public MonitorDevice
{
public:
    [[nodiscard]] std::optional<int> readPercent() override
    {
        const PhysicalMonitor monitor;
        DWORD minimum = 0;
        DWORD current = 0;
        DWORD maximum = 0;
        if (monitor.handle() == nullptr || GetMonitorBrightness(monitor.handle(), &minimum, &current, &maximum) == FALSE)
            return std::nullopt;
        return percentOfRange(static_cast<int>(current), static_cast<int>(minimum), static_cast<int>(maximum));
    }

    [[nodiscard]] bool writePercent(int percent) override
    {
        const PhysicalMonitor monitor;
        DWORD minimum = 0;
        DWORD current = 0;
        DWORD maximum = 0;
        // The range is asked for again before a write: the value written is in the screen's own units.
        if (monitor.handle() == nullptr || GetMonitorBrightness(monitor.handle(), &minimum, &current, &maximum) == FALSE)
            return false;
        const std::optional<int> raw = rawOfPercentInRange(percent, static_cast<int>(minimum), static_cast<int>(maximum));
        return raw && SetMonitorBrightness(monitor.handle(), static_cast<DWORD>(*raw)) != FALSE;
    }
};

} // namespace

std::unique_ptr<MonitorDevice> createMainMonitor()
{
    return std::make_unique<WindowsMonitorDevice>();
}

} // namespace galleond
