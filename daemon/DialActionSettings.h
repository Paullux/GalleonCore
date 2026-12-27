// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QByteArray>
#include <QString>

#include <cstdint>
#include <optional>

namespace galleond {

// What the two dials do when they are turned without a press (dial-actions.json), written by the settings window and read by galleond:
//
//   {"version":2,"volume":true,"right":"seek","monitor":false,"module":false,"rgb":false}
//
// `volume`: the left dial changes the system volume. `right`: what the right dial does when it is turned, ONE of two modes and never both:
// "seek" moves forward and back in the media that plays (what it always did), "brightness" changes the brightness of the targets that are ticked.
// `monitor`, `module` and `rgb` are those targets: the main screen, the module (its screen, keys and rings) and the keyboard lighting; they only
// count in the brightness mode, and with none ticked the right dial then does nothing. A missing file means what the dials did before it existed:
// the volume on the left, the seek on the right. A file of version 1 (no `right`) is still read: the brightness mode when a target is ticked, else
// the seek, which is what such a file meant.
// This file only records the choices. What is applied, and to which device, is decided where each device is driven (DialLevels.h holds the rule of
// the levels). It says nothing about key presses and holds no level.
// Like every file read from disk it is untrusted: a bounded size, exactly the keys of its version, four booleans, or nothing at all.
inline constexpr qint64 MaxDialActionSettingsBytes = 512;

enum class RightDialMode : std::uint8_t { Seek, Brightness };

struct DialActionSettings
{
    bool volume = true;
    RightDialMode right = RightDialMode::Seek;
    bool monitor = false;
    bool module = false;
    bool rgb = false;

    // The right dial is a brightness dial in the brightness mode, whatever is ticked (with nothing ticked it then does nothing).
    [[nodiscard]] bool brightnessActive() const { return right == RightDialMode::Brightness; }

    friend bool operator==(const DialActionSettings &, const DialActionSettings &) = default;
};

// What a turn of a dial would do, for the decision below.
enum class TurnKind : std::uint8_t { Volume, Seek, Other };
// Whether a turn of a dial goes through. The left dial (dial 0) changes the system volume only when the volume is chosen; the right dial (dial 1)
// seeks in the media only in the seek mode; everything else (the choice of a theme or of a wallpaper) is not decided by this file. Pure.
inline constexpr int LeftDial = 0;
inline constexpr int RightDial = 1;
[[nodiscard]] bool dialTurnIsAllowed(const DialActionSettings &settings, int dial, TurnKind kind);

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
