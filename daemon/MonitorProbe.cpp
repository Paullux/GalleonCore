// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

#include "MonitorProbe.h"

#include "MonitorBrightness.h"

#include <algorithm>

#ifndef Q_OS_WIN
namespace galleond {
MonitorProbeResult probeMonitors()
{
    MonitorProbeResult result;
    result.platform = QStringLiteral("not Windows");
    result.problem = QStringLiteral("No backend for the screen's brightness is built on this system yet: nothing was measured.");
    return result;
}

MonitorWriteProbe probeMonitorWrite()
{
    MonitorWriteProbe probe;
    probe.platform = QStringLiteral("not Windows");
    probe.problem = QStringLiteral("No backend for the screen's brightness is built on this system yet: nothing was written.");
    return probe;
}
} // namespace galleond
#endif

namespace galleond {

std::vector<int> writeProbeValues(int current, int minimum, int maximum)
{
    if (maximum <= minimum || current < minimum || current > maximum)
        return {};
    const int step = std::max(1, (maximum - minimum) / 10);
    const int direction = current - 3 * step >= minimum ? -1 : 1;
    if (direction > 0 && current + 3 * step > maximum)
        return {}; // no room for three distinct values on either side
    return {current + direction * step, current + direction * 2 * step, current + direction * 3 * step};
}

namespace {
QString describeStep(const MonitorWriteStep &step)
{
    QString text = QStringLiteral("wrote %1: %2 in %3 ms").arg(step.written).arg(step.accepted ? QStringLiteral("accepted") : QStringLiteral("REFUSED")).arg(step.writeMilliseconds);
    if (step.readBack)
        text += QStringLiteral(", read back %1 in %2 ms").arg(*step.readBack).arg(step.readMilliseconds);
    else
        text += QStringLiteral(", the read back did not answer");
    return text;
}
} // namespace

QString formatWriteProbe(const MonitorWriteProbe &probe)
{
    QString text;
    text += QStringLiteral("Screen brightness WRITE measurement (the original value is put back)\n");
    text += QStringLiteral("System: %1\n").arg(probe.platform);
    if (!probe.problem.isEmpty()) {
        text += QStringLiteral("Result: %1\n").arg(probe.problem);
        return text;
    }
    text += QStringLiteral("Range: minimum %1, maximum %2; the screen held %3\n").arg(probe.minimum).arg(probe.maximum).arg(probe.original);
    int index = 0;
    for (const MonitorWriteStep &step : probe.steps)
        text += QStringLiteral("  Write %1: %2\n").arg(++index).arg(describeStep(step));
    text += QStringLiteral("  Restore: %1\n").arg(describeStep(probe.restore));
    text += QStringLiteral("The original value %1 is held again: %2\n").arg(probe.original).arg(probe.restored ? QStringLiteral("yes") : QStringLiteral("NO, set the brightness back on the screen yourself"));
    return text;
}

QString formatProbe(const MonitorProbeResult &result)
{
    QString text;
    text += QStringLiteral("Screen brightness measurement (read only, nothing was written)\n");
    text += QStringLiteral("System: %1\n").arg(result.platform);
    if (!result.problem.isEmpty()) {
        text += QStringLiteral("Result: %1\n").arg(result.problem);
        return text;
    }
    text += QStringLiteral("Monitors found: %1\n").arg(result.monitors.size());
    int index = 0;
    for (const MonitorProbeEntry &monitor : result.monitors) {
        ++index;
        text += QStringLiteral("\nMonitor %1: %2%3\n").arg(index).arg(monitor.description.isEmpty() ? QStringLiteral("(no name)") : monitor.description,
                                                              monitor.primary ? QStringLiteral(" [main screen]") : QString());
        text += QStringLiteral("  Brightness in its capabilities: %1\n").arg(monitor.brightnessSupported ? QStringLiteral("yes") : QStringLiteral("no"));
        if (monitor.current && monitor.minimum && monitor.maximum) {
            const std::optional<int> percent = percentOfRange(*monitor.current, *monitor.minimum, *monitor.maximum);
            text += QStringLiteral("  Answered: minimum %1, current %2, maximum %3").arg(*monitor.minimum).arg(*monitor.current).arg(*monitor.maximum);
            if (percent)
                text += QStringLiteral(" (%1 % of its range)").arg(*percent);
            text += QLatin1Char('\n');
        } else {
            text += QStringLiteral("  Answered: no\n");
        }
        if (monitor.readMilliseconds >= 0)
            text += QStringLiteral("  The read took %1 ms\n").arg(monitor.readMilliseconds);
        if (!monitor.note.isEmpty())
            text += QStringLiteral("  Note: %1\n").arg(monitor.note);
    }
    return text;
}

} // namespace galleond
