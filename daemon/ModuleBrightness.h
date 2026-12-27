// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QObject>

namespace galleon {
class StreamDeck;
}

namespace galleond {

// The brightness of the module's screen and keys (feature report 03 08 <0-100>, galleon::StreamDeck::setBrightness) that the right dial chose, in the brightness
// mode (DialActionSettings.h). It is the one place that sends it, besides the night mode (NightController.h, which puts it to 0 and gives it back).
//
// Until the person turns the dial nothing is sent at all: the module keeps the brightness it has, as before. Once chosen, the level is sent again when the module
// comes back (reapply), and never while the night lasts: the dark is the night's, so a dial used (or a module replugged) in the night does not light it.
// The level only lives as long as galleond: it is not written to any file, and the brightness of the module itself is not saved to its flash (no such report is
// ever sent). `deck` is not owned and must outlive this object; it may not be open.
class ModuleBrightness : public QObject
{
    Q_OBJECT

public:
    explicit ModuleBrightness(galleon::StreamDeck *deck, QObject *parent = nullptr);

    // The level chosen, 0 to 100 (clamped); full until one is chosen.
    [[nodiscard]] int level() const { return m_level; }
    [[nodiscard]] bool chosen() const { return m_chosen; }

    // Chooses a level and sends it when the module is open and it is not night. True when it was sent, or there is nothing to send yet (it is sent by reapply()).
    bool set(int percent);
    // The module came back: the chosen level is sent again (nothing if none was chosen, or during the night).
    void reapply();
    // The night starts or ends: nothing is sent while it lasts.
    void setNight(bool night) { m_night = night; }

Q_SIGNALS:
    // A level was chosen (the same level again too: the screen shows it each time the dial turns).
    void levelChosen(int percent);

private:
    bool send();

    galleon::StreamDeck *m_deck;
    int m_level = 100;
    bool m_chosen = false;
    bool m_night = false;
};

} // namespace galleond
