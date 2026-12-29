// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

#include "DialActionsSummary.h"

#include <QCoreApplication>
#include <QStringList>

namespace bosun {

bool mainScreenBrightnessApplied(bool windows, const QString &desktops)
{
    return windows || desktops.split(QLatin1Char(':'), Qt::SkipEmptyParts).contains(QStringLiteral("KDE"), Qt::CaseInsensitive);
}

QString dialActionsSummary(const galleond::DialActionSettings &settings, bool mainScreenApplied)
{
    const auto words = [](const char *text) { return QCoreApplication::translate("DialActionsSummary", text); };
    QStringList lines;
    lines << words("Your choices are saved.");
    lines << (settings.volume ? words("Left dial: volume.") : words("Left dial: no action."));
    if (!settings.brightnessActive()) {
        lines << words("Right dial: moves forward and back in the media.");
        return lines.join(QLatin1Char('\n'));
    }
    QStringList targets;
    if (settings.module)
        targets << words("module");
    if (settings.rgb)
        targets << words("RGB part");
    if (settings.monitor && mainScreenApplied)
        targets << words("main screen");
    lines << (targets.isEmpty() ? words("Right dial: brightness, but no target that applies is ticked: it does nothing.")
                                : words("Right dial: brightness of: %1.").arg(targets.join(QStringLiteral(", "))));
    if (settings.monitor && !mainScreenApplied)
        lines << words("The brightness of the main screen is applied only on Windows and KDE Plasma for now.");
    return lines.join(QLatin1Char('\n'));
}

} // namespace bosun
