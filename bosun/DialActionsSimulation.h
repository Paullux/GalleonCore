// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <DialLevels.h>

#include <QObject>
#include <QString>

#include <cstdint>

namespace bosun {

// The simulation behind the "Actions without a press" section of the Dials tab (`--simulate-dials`): the left dial changes a volume, the right dial the
// brightness of the ticked targets together, with the rules of galleond::turnBrightness. EVERYTHING IS IN MEMORY: no device is read or written, no file
// is saved, no desktop setting is touched (this application never opens the module). It lets the owner see and try the planned behaviour before any
// of it is applied to a real device. The monitor "answers DDC/CI" and the 24-hour keyboard curve "is on" only because the two simulation checkboxes say so.
class DialActionsSimulation : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int volume READ volume NOTIFY changed)
    Q_PROPERTY(bool volumeTicked READ volumeTicked WRITE setVolumeTicked NOTIFY changed)
    Q_PROPERTY(bool rightBrightness READ rightBrightness WRITE setRightBrightness NOTIFY changed) // the right dial: brightness (true) or media seek (false)
    Q_PROPERTY(bool monitorTicked READ monitorTicked WRITE setMonitorTicked NOTIFY changed)
    Q_PROPERTY(bool moduleTicked READ moduleTicked WRITE setModuleTicked NOTIFY changed)
    Q_PROPERTY(bool rgbTicked READ rgbTicked WRITE setRgbTicked NOTIFY changed)
    Q_PROPERTY(int monitorLevel READ monitorLevel NOTIFY changed)
    Q_PROPERTY(int moduleLevel READ moduleLevel NOTIFY changed)
    Q_PROPERTY(int rgbLevel READ rgbLevel NOTIFY changed)
    Q_PROPERTY(bool monitorAnswers READ monitorAnswers WRITE setMonitorAnswers NOTIFY changed) // simulated DDC/CI
    Q_PROPERTY(bool rgbCurveOn READ rgbCurveOn WRITE setRgbCurveOn NOTIFY changed)             // simulated 24-hour curve
    Q_PROPERTY(bool rgbAvailable READ rgbAvailable NOTIFY changed)
    Q_PROPERTY(QString lcdLabel READ lcdLabel NOTIFY changed) // what the LCD of the module names: "Volume", "Brightness", or "" when it shows nothing
    Q_PROPERTY(int lcdLevel READ lcdLevel NOTIFY changed)     // 0 to 100, -1 when it shows nothing

public:
    explicit DialActionsSimulation(QObject *parent = nullptr);

    [[nodiscard]] int volume() const { return m_volume; }
    [[nodiscard]] bool volumeTicked() const { return m_volumeTicked; }
    [[nodiscard]] bool rightBrightness() const { return m_rightBrightness; }
    [[nodiscard]] bool monitorTicked() const { return target(galleond::BrightnessTarget::MainMonitor).selected; }
    [[nodiscard]] bool moduleTicked() const { return target(galleond::BrightnessTarget::Module).selected; }
    [[nodiscard]] bool rgbTicked() const { return target(galleond::BrightnessTarget::Rgb).selected; }
    [[nodiscard]] int monitorLevel() const { return target(galleond::BrightnessTarget::MainMonitor).level; }
    [[nodiscard]] int moduleLevel() const { return target(galleond::BrightnessTarget::Module).level; }
    [[nodiscard]] int rgbLevel() const { return target(galleond::BrightnessTarget::Rgb).level; }
    [[nodiscard]] bool monitorAnswers() const { return target(galleond::BrightnessTarget::MainMonitor).available; }
    [[nodiscard]] bool rgbCurveOn() const { return m_rgbCurveOn; }
    [[nodiscard]] bool rgbAvailable() const { return !m_rgbCurveOn; }
    [[nodiscard]] QString lcdLabel() const;
    [[nodiscard]] int lcdLevel() const;

    void setVolumeTicked(bool ticked);
    void setRightBrightness(bool brightness);
    void setMonitorTicked(bool ticked);
    void setModuleTicked(bool ticked);
    void setRgbTicked(bool ticked);
    void setMonitorAnswers(bool answers);
    void setRgbCurveOn(bool on);

    // Turns of the dials, in notches (positive: clockwise). The left dial does nothing when the volume is not ticked, the right one nothing unless the brightness
    // mode is chosen and a target takes part (in the seek mode the real dial scrolls the media, which this preview does not show).
    Q_INVOKABLE void turnLeft(int notches);
    Q_INVOKABLE void turnRight(int notches);

Q_SIGNALS:
    void changed();

private:
    enum class Shown : std::uint8_t { Nothing, Volume, Brightness };
    [[nodiscard]] const galleond::LevelTarget &target(galleond::BrightnessTarget which) const
    {
        return m_brightness.targets.at(static_cast<std::size_t>(which));
    }
    void select(galleond::BrightnessTarget which, bool ticked);

    int m_volume = 45;
    bool m_volumeTicked = true;
    bool m_rightBrightness = true; // the preview exists to show the brightness: it starts in that mode
    bool m_rgbCurveOn = false;
    galleond::BrightnessState m_brightness;
    Shown m_shown = Shown::Nothing;
};

} // namespace bosun
