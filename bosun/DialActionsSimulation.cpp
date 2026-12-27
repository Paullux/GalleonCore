// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

#include "DialActionsSimulation.h"

using galleond::BrightnessTarget;

namespace bosun {

DialActionsSimulation::DialActionsSimulation(QObject *parent) : QObject(parent)
{
    // The example of the owner's mockup (26 December 2026): the volume at 45 %, the monitor at 80 %, the module at 50 %, the keyboard lighting at 20 %.
    m_brightness.targets[static_cast<std::size_t>(BrightnessTarget::MainMonitor)] = {.selected = true, .available = true, .level = 80};
    m_brightness.targets[static_cast<std::size_t>(BrightnessTarget::Module)] = {.selected = true, .available = true, .level = 50};
    m_brightness.targets[static_cast<std::size_t>(BrightnessTarget::Rgb)] = {.selected = true, .available = true, .level = 20};
}

QString DialActionsSimulation::lcdLabel() const
{
    switch (m_shown) {
    case Shown::Volume: return tr("Volume");
    case Shown::Brightness: return tr("Brightness");
    case Shown::Nothing: break;
    }
    return {};
}

int DialActionsSimulation::lcdLevel() const
{
    switch (m_shown) {
    case Shown::Volume: return m_volume;
    case Shown::Brightness: return galleond::lowestLevel(m_brightness).value_or(-1);
    case Shown::Nothing: break;
    }
    return -1;
}

void DialActionsSimulation::setRightBrightness(bool brightness)
{
    if (brightness == m_rightBrightness)
        return;
    m_rightBrightness = brightness;
    Q_EMIT changed();
}

void DialActionsSimulation::setVolumeTicked(bool ticked)
{
    if (ticked == m_volumeTicked)
        return;
    m_volumeTicked = ticked;
    Q_EMIT changed();
}

void DialActionsSimulation::select(BrightnessTarget which, bool ticked)
{
    const galleond::BrightnessState next = galleond::withSelection(m_brightness, which, ticked);
    if (next == m_brightness)
        return;
    m_brightness = next;
    Q_EMIT changed();
}

void DialActionsSimulation::setMonitorTicked(bool ticked) { select(BrightnessTarget::MainMonitor, ticked); }
void DialActionsSimulation::setModuleTicked(bool ticked) { select(BrightnessTarget::Module, ticked); }
void DialActionsSimulation::setRgbTicked(bool ticked) { select(BrightnessTarget::Rgb, ticked); }

void DialActionsSimulation::setMonitorAnswers(bool answers)
{
    const galleond::BrightnessState next = galleond::withAvailability(m_brightness, BrightnessTarget::MainMonitor, answers);
    if (next == m_brightness)
        return;
    m_brightness = next;
    Q_EMIT changed();
}

void DialActionsSimulation::setRgbCurveOn(bool on)
{
    if (on == m_rgbCurveOn)
        return;
    m_rgbCurveOn = on;
    m_brightness = galleond::withAvailability(m_brightness, BrightnessTarget::Rgb, !on);
    Q_EMIT changed();
}

void DialActionsSimulation::turnLeft(int notches)
{
    if (!m_volumeTicked || notches == 0)
        return;
    m_volume = galleond::turnVolume(m_volume, notches);
    m_shown = Shown::Volume;
    Q_EMIT changed();
}

void DialActionsSimulation::turnRight(int notches)
{
    if (notches == 0 || !m_rightBrightness || !galleond::lowestLevel(m_brightness))
        return;
    m_brightness = galleond::turnBrightness(m_brightness, notches);
    m_shown = Shown::Brightness;
    Q_EMIT changed();
}

} // namespace bosun
