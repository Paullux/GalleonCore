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
    // `problem` gets the step that failed and the system's error code (for the record of diagnostics), and is emptied first.
    explicit PhysicalMonitor(QString &problem)
    {
        problem.clear();
        const POINT origin{0, 0};
        const HMONITOR main = MonitorFromPoint(origin, MONITOR_DEFAULTTOPRIMARY);
        DWORD count = 0;
        if (main == nullptr) {
            problem = QStringLiteral("no main display (MonitorFromPoint)");
            return;
        }
        if (GetNumberOfPhysicalMonitorsFromHMONITOR(main, &count) == FALSE) {
            problem = QStringLiteral("GetNumberOfPhysicalMonitorsFromHMONITOR failed, error %1").arg(GetLastError());
            return;
        }
        if (count == 0) {
            problem = QStringLiteral("the main display has no physical monitor");
            return;
        }
        m_monitors.resize(count);
        if (GetPhysicalMonitorsFromHMONITOR(main, count, m_monitors.data()) == FALSE) {
            problem = QStringLiteral("GetPhysicalMonitorsFromHMONITOR failed, error %1").arg(GetLastError());
            m_monitors.clear();
            return;
        }
        m_found = true;
    }
    PhysicalMonitor(const PhysicalMonitor &) = delete;
    PhysicalMonitor &operator=(const PhysicalMonitor &) = delete;
    ~PhysicalMonitor()
    {
        if (!m_monitors.empty())
            DestroyPhysicalMonitors(static_cast<DWORD>(m_monitors.size()), m_monitors.data());
    }
    // Whether the system gave a physical monitor. NOT whether its handle is non-zero: on the owner's machine (an LG screen on DisplayPort) the API answers success with
    // a first handle of 0, and every call that takes it works (--measure-monitor, PowerShell); a test of the handle against zero made galleond refuse a screen that answers.
    [[nodiscard]] bool found() const { return m_found; }
    [[nodiscard]] HANDLE handle() const { return m_found ? m_monitors.front().hPhysicalMonitor : nullptr; }

private:
    std::vector<PHYSICAL_MONITOR> m_monitors;
    bool m_found = false;
};

class WindowsMonitorDevice final : public MonitorDevice
{
public:
    [[nodiscard]] std::optional<int> readPercent() override
    {
        const PhysicalMonitor monitor(m_problem);
        DWORD minimum = 0;
        DWORD current = 0;
        DWORD maximum = 0;
        if (!monitor.found()) {
            if (m_problem.isEmpty())
                m_problem = QStringLiteral("no physical monitor for the main display");
            return std::nullopt;
        }
        if (GetMonitorBrightness(monitor.handle(), &minimum, &current, &maximum) == FALSE) {
            m_problem = QStringLiteral("GetMonitorBrightness failed, error %1").arg(GetLastError());
            return std::nullopt;
        }
        const std::optional<int> level = percentOfRange(static_cast<int>(current), static_cast<int>(minimum), static_cast<int>(maximum));
        if (!level)
            m_problem = QStringLiteral("the screen answered a range that is not usable (minimum %1, maximum %2)").arg(minimum).arg(maximum);
        return level;
    }

    [[nodiscard]] bool writePercent(int percent) override
    {
        const PhysicalMonitor monitor(m_problem);
        DWORD minimum = 0;
        DWORD current = 0;
        DWORD maximum = 0;
        if (!monitor.found()) {
            if (m_problem.isEmpty())
                m_problem = QStringLiteral("no physical monitor for the main display");
            return false;
        }
        // The range is asked for again before a write: the value written is in the screen's own units.
        if (GetMonitorBrightness(monitor.handle(), &minimum, &current, &maximum) == FALSE) {
            m_problem = QStringLiteral("GetMonitorBrightness failed, error %1").arg(GetLastError());
            return false;
        }
        const std::optional<int> raw = rawOfPercentInRange(percent, static_cast<int>(minimum), static_cast<int>(maximum));
        if (!raw) {
            m_problem = QStringLiteral("the screen answered a range that is not usable (minimum %1, maximum %2)").arg(minimum).arg(maximum);
            return false;
        }
        if (SetMonitorBrightness(monitor.handle(), static_cast<DWORD>(*raw)) == FALSE) {
            m_problem = QStringLiteral("SetMonitorBrightness failed, error %1").arg(GetLastError());
            return false;
        }
        return true;
    }

    [[nodiscard]] QString lastProblem() const override { return m_problem; }
    [[nodiscard]] QString description() const override { return QStringLiteral("Windows dxva2 (first physical monitor of the main display)"); }

private:
    QString m_problem; // written and read only on MonitorBrightnessLink's thread, one call at a time
};

} // namespace

std::unique_ptr<MonitorDevice> createMainMonitor()
{
    return std::make_unique<WindowsMonitorDevice>();
}

} // namespace galleond
