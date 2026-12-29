// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "MonitorBrightness.h"

#include <QList>
#include <QString>

#include <optional>

namespace galleond {

// The main screen's brightness on KDE Plasma, through Plasma's own service (org.kde.ScreenBrightness, run by PowerDevil, Plasma 6): it already talks to the screen
// (DDC/CI or the backlight of a laptop), so galleond neither installs nor runs anything, and does not compete with Plasma for the screen. Measured on the owner's
// machine (Plasma 6.6.7, an LG screen on DisplayPort), read-only and with a write by busctl:
//   - /org/kde/ScreenBrightness has the property DisplaysDBusNames (as), here "display0";
//   - /org/kde/ScreenBrightness/<name> has, on org.kde.ScreenBrightness.Display, the properties Brightness (i, 10000), MaxBrightness (i, 10000), IsInternal (b) and
//     Label (s, "LG Electronics LG HDR WQHD": the make and the model, not the connector), and the method SetBrightness(iu) (the value, then flags: 0 is used);
//   - SetBrightness returned in 2 to 4 ms (the write is queued by PowerDevil, which does the DDC/CI itself), and Brightness answered the new value at once.
// What the service answers is data from outside: the names of the displays, the labels and the numbers are checked before they are used (below).

// What Qt says about the main screen, taken on the main thread when the device is made. The service labels its displays with the make's full name and the model
// ("LG Electronics LG HDR WQHD") while Qt's manufacturer is the code of the EDID ("GSM"): only the model can be compared, so a display is the main screen when its
// label holds the model.
struct ScreenIdentity
{
    QString manufacturer; // kept for the record only: it is not comparable with the label
    QString model;
    bool onlyScreen = false; // the computer has one screen: the only display of the service is then that screen, even if the names do not match
};

struct KdeDisplay
{
    QString name; // the last part of its object path, as the service gave it
    QString label;
};

// A name the service may give to a display: letters, digits and underscores, bounded. Anything else is dropped (it becomes part of an object path).
[[nodiscard]] bool isDisplayName(const QString &name);

// The display of the main screen, or nothing when it cannot be told for sure: the one whose label holds the model, ignoring case and spacing; two displays that match (two identical screens) are not told apart, so none is chosen. With a single screen and a single display, that display.
// Pure.
[[nodiscard]] std::optional<QString> chooseKdeDisplay(const QList<KdeDisplay> &displays, const ScreenIdentity &main);

// The service as a MonitorDevice. Every call asks the service again (the displays, then the one value), from MonitorBrightnessLink's thread, with a time limit of
// its own. `service` is the bus name of the service (a test gives its own).
class KdeMonitorDevice final : public MonitorDevice
{
public:
    explicit KdeMonitorDevice(ScreenIdentity main, QString service = QStringLiteral("org.kde.ScreenBrightness"));

    [[nodiscard]] std::optional<int> readPercent() override;
    [[nodiscard]] bool writePercent(int percent) override;
    [[nodiscard]] QString lastProblem() const override { return m_problem; }
    [[nodiscard]] QString description() const override { return QStringLiteral("KDE Plasma screen brightness service (org.kde.ScreenBrightness)"); }

private:
    struct Range
    {
        QString name;
        int value = 0;
        int maximum = 0;
    };
    [[nodiscard]] std::optional<Range> mainRange();

    ScreenIdentity m_main;
    QString m_service;
    QString m_problem; // written and read only on MonitorBrightnessLink's thread, one call at a time
};

} // namespace galleond
