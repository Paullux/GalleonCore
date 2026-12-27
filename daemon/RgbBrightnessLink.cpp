// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

#include "RgbBrightnessLink.h"

#include "BrightnessScheduler.h"
#include "DialLevels.h"
#include "KeyboardController.h"
#include "LightingController.h"
#include "LightingLevelScheduler.h"
#include "PagesController.h"

#include <QDebug>

#include <optional>

namespace galleond {

RgbBrightnessLink::RgbBrightnessLink(PagesController &pages, KeyboardController &keyboard, BrightnessScheduler &brightnessCurve, LightingController &lighting,
                                     LightingLevelScheduler &lightingLevel, int restMs, QObject *parent)
    : QObject(parent), m_pages(pages), m_keyboard(keyboard), m_brightnessCurve(brightnessCurve), m_lighting(lighting), m_lightingLevel(lightingLevel)
{
    m_rest.setSingleShot(true);
    m_rest.setInterval(restMs);
    connect(&m_rest, &QTimer::timeout, this, &RgbBrightnessLink::writeLegacy);

    connect(&m_brightnessCurve, &BrightnessScheduler::curveActiveChanged, this, &RgbBrightnessLink::refreshAllowed);
    connect(&m_lightingLevel, &LightingLevelScheduler::curveActiveChanged, this, &RgbBrightnessLink::refreshAllowed);
    connect(&m_lighting, &LightingController::activeChanged, this, [this] {
        refreshAllowed();
        refreshLevel(); // the other kind of lighting: its level is another one
    });
    // A new appearance (saved from Bosun) gives its own level back: what the dial chose before is no longer in force.
    connect(&m_lighting.announcer(), &AppearanceAnnouncer::appearanceSet, this, [this] {
        m_lightingLevel.setDialLevel(std::nullopt);
        if (direct())
            refreshLevel();
    });
    connect(&m_keyboard, &KeyboardController::brightnessRead, this, [this](int value, bool ok, const QString &) { onKeyboardLevel(value, ok); });
    connect(&m_keyboard, &KeyboardController::brightnessWritten, this, [this](int value, bool ok, const QString &) { onKeyboardLevel(value, ok); });
    connect(&m_pages, &PagesController::rgbLevelWanted, this, &RgbBrightnessLink::refreshLevel);
    connect(&m_pages, &PagesController::keyboardBrightnessChosen, this, &RgbBrightnessLink::onChosen);
    refreshAllowed();
}

bool RgbBrightnessLink::direct() const
{
    return m_lighting.active();
}

void RgbBrightnessLink::refreshAllowed()
{
    m_pages.setRgbAllowed(direct() ? !m_lightingLevel.curveActive() : !m_brightnessCurve.curveActive());
}

void RgbBrightnessLink::refreshLevel()
{
    if (direct())
        m_pages.setRgbLevel(percentOfKeyboardBrightness(m_lighting.chosenLevel())); // the night's dark is not a level the person chose
    else
        m_keyboard.ReadBrightness(); // a read, never a write; the answer comes with brightnessRead
}

void RgbBrightnessLink::onKeyboardLevel(int value, bool ok)
{
    if (!ok || direct())
        return; // in direct lighting the keyboard's own brightness is not the one that counts
    m_heldPercent = percentOfKeyboardBrightness(value);
    m_pages.setRgbLevel(m_heldPercent);
}

void RgbBrightnessLink::onChosen(int percent)
{
    if (direct()) {
        m_lightingLevel.setDialLevel(keyboardBrightnessOfPercent(percent)); // a factor on the colours: nothing is written to the keyboard
        return;
    }
    m_dialPercent = percent;
    m_rest.start(); // every notch restarts the rest
}

void RgbBrightnessLink::writeLegacy()
{
    if (direct() || m_dialPercent < 0 || m_dialPercent == m_heldPercent || m_brightnessCurve.curveActive())
        return; // nothing to change, or the lighting or the curve took over meanwhile
    if (!m_keyboard.SetBrightness(keyboardBrightnessOfPercent(m_dialPercent)))
        qWarning() << "galleond: the keyboard brightness chosen by the dial was refused";
}

} // namespace galleond
