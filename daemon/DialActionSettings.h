// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QByteArray>
#include <QString>

#include <optional>

namespace galleond {

// What the two dials do when they are turned without a press (dial-actions.json), written by the settings window and read by galleond:
//
//   {"version":1,"volume":true,"monitor":false,"module":false,"rgb":false}
//
// `volume`: the left dial changes the system volume. `monitor`, `module` and `rgb`: the right dial changes the brightness of the main screen, of the
// module (its screen, keys and rings) and of the keyboard lighting; when none of the three is ticked the right dial keeps the action it has without
// this file. A missing file means what the dials did before it existed: the volume, and no brightness.
// This file only records the choices. What is applied, and to which device, is decided where each device is driven (DialLevels.h holds the rule of
// the levels). It says nothing about key presses and holds no level.
// Like every file read from disk it is untrusted: a bounded size, exactly the keys of its version, four booleans, or nothing at all.
inline constexpr qint64 MaxDialActionSettingsBytes = 512;

struct DialActionSettings
{
    bool volume = true;
    bool monitor = false;
    bool module = false;
    bool rgb = false;

    // The right dial is a brightness dial only when at least one target is ticked.
    [[nodiscard]] bool brightnessActive() const { return monitor || module || rgb; }

    friend bool operator==(const DialActionSettings &, const DialActionSettings &) = default;
};

// Whether a turn of a dial goes through. Only the left dial (dial 0) changes the system volume, and only when the volume is chosen; everything else
// (the seek of the right dial, the choice of a theme or of a wallpaper) is not decided by this file. Pure.
inline constexpr int LeftDial = 0;
[[nodiscard]] bool dialTurnIsAllowed(const DialActionSettings &settings, int dial, bool changesVolume);

[[nodiscard]] QByteArray encodeDialActionSettings(const DialActionSettings &settings);
// nullopt for anything out of shape; `why`, when given, receives a short reason for the log (never the file's content).
[[nodiscard]] std::optional<DialActionSettings> parseDialActionSettings(const QByteArray &bytes, QString *why = nullptr);

// ~/.config/galleoncore/dial-actions.json (the config folder of the platform).
[[nodiscard]] QString dialActionSettingsPath();
// Atomic (written aside, then renamed). False on failure.
[[nodiscard]] bool writeDialActionSettings(const QString &path, const DialActionSettings &settings);
// Nothing for a missing, unreadable, oversized or invalid file.
[[nodiscard]] std::optional<DialActionSettings> readDialActionSettings(const QString &path, QString *why = nullptr);

} // namespace galleond
