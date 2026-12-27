// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

#include "MonitorProbe.h"

#include "MonitorBrightness.h"

#ifndef Q_OS_WIN
namespace galleond {
MonitorProbeResult probeMonitors()
{
    MonitorProbeResult result;
    result.platform = QStringLiteral("not Windows");
    result.problem = QStringLiteral("No backend for the screen's brightness is built on this system yet: nothing was measured.");
    return result;
}
} // namespace galleond
#endif

namespace galleond {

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
            const std::optional<int> percent = percentOfRaw(*monitor.current - *monitor.minimum, *monitor.maximum - *monitor.minimum);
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
