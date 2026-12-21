// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QByteArray>
#include <QString>

#include <optional>

namespace galleond {

// "Keyboard only": galleond runs the keyboard side and never opens, writes to or keeps alive the Stream Deck module, so another program (the Elgato
// application) can keep it. The command line option `--keyboard-only` forces it; this is the same choice as a setting that survives a restart, so that
// every way of starting galleond (Bosun's Start button, the Windows startup entry, systemd) behaves the same.
//
//   keyboard-only.json   {"version":1,"keyboardOnly":true}   written by Bosun (the choice of the person), read by galleond when it starts
//
// OFF unless the person chose it. Like every file read from disk it is untrusted: a bounded size, exactly the keys above, a boolean, or nothing at all
// (nothing means "off"). The file says nothing about the keyboard or key presses, and nothing is written to any device.
inline constexpr qint64 MaxDaemonModeBytes = 256;

[[nodiscard]] QByteArray encodeKeyboardOnly(bool keyboardOnly);
[[nodiscard]] std::optional<bool> parseKeyboardOnly(const QByteArray &bytes, QString *why = nullptr);

// ~/.config/galleoncore/keyboard-only.json (the config folder of the platform).
[[nodiscard]] QString keyboardOnlyPath();
// Atomic (written aside, then renamed). False on failure.
[[nodiscard]] bool writeKeyboardOnly(const QString &path, bool keyboardOnly);
// Nothing for a missing, unreadable, oversized or invalid file.
[[nodiscard]] std::optional<bool> readKeyboardOnly(const QString &path, QString *why = nullptr);

// Whether galleond runs without the module, pure. The option on the command line always wins. The saved choice applies only when none of the options
// that exist to draw on the module (--test-keys, --show-calibration, ...) was given: those are explicit one-shot tools for the module, so a saved
// choice does not turn them into an error.
[[nodiscard]] bool keyboardOnlyChosen(bool optionGiven, bool moduleToolAsked, std::optional<bool> saved);

} // namespace galleond
