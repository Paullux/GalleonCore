// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QObject>
#include <QTimer>

namespace galleond {

class BrightnessScheduler;
class KeyboardController;
class LightingController;
class LightingLevelScheduler;
class PagesController;

// The keyboard lighting as a target of the brightness dial of the module (the "RGB part" box of the Dials tab). The module side (the pages, which own the dials) and the
// keyboard side never call each other: this object is the one place where they meet, wired by main.cpp, so that neither knows the other.
//
// The keyboard has TWO kinds of lighting, and the brightness is not the same thing in each:
// - Legacy lighting (the keyboard's own effects): the brightness is the keyboard's own property, written through KeyboardController. The value may reach the
//   keyboard's own memory, so it is written ONCE, after the dial has rested (`restMs`), never at every notch, and never when it is already the keyboard's.
//   Its 24-hour curve (BrightnessScheduler) holds that brightness when it is on: the box is then not available.
// - GalleonCore's direct lighting (the live lighting): the keyboard's own brightness is left alone (it is held at full) and the level is a software factor on the
//   colours, so it is changed as often as the dial turns and nothing is written to the keyboard (LightingController::setLevelOverride, through
//   LightingLevelScheduler::setDialLevel). Its own 24-hour curve (lighting-level-curve.json) holds the level when it is on: the box is then not available.
// Which one is in force is whether the live lighting is on; the level the box starts from is read back (the keyboard's property, or the level of the colours),
// never assumed. A new appearance saved from Bosun gives the appearance's own level back (the dial's level is dropped).
class RgbBrightnessLink : public QObject
{
    Q_OBJECT

public:
    // None of the objects is owned; they must outlive this one. Connect it after the keyboard is paused by the lighting (main.cpp), the order the signals fire in.
    RgbBrightnessLink(PagesController &pages, KeyboardController &keyboard, BrightnessScheduler &brightnessCurve, LightingController &lighting,
                      LightingLevelScheduler &lightingLevel, int restMs = 500, QObject *parent = nullptr);

private:
    [[nodiscard]] bool direct() const;
    void refreshAllowed();
    void refreshLevel();
    void onChosen(int percent);
    void writeLegacy();
    void onKeyboardLevel(int value, bool ok);

    PagesController &m_pages;
    KeyboardController &m_keyboard;
    BrightnessScheduler &m_brightnessCurve;
    LightingController &m_lighting;
    LightingLevelScheduler &m_lightingLevel;
    QTimer m_rest;
    int m_dialPercent = -1; // the level the dial chose, waiting for the rest (legacy lighting)
    int m_heldPercent = -1; // what the keyboard held when last read or written (legacy lighting)
};

} // namespace galleond
