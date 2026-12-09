// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QByteArray>
#include <QString>

#include <optional>

namespace galleond {

// What the Stream Deck module shows now, as galleond tells Bosun (module-view.json, in the user's configuration folder, next to lighting-state.json): the page on the keys, the
// theme that page belongs to, and which kind of picture covers the module. One current value, overwritten, never a history. It says WHAT IS SHOWN, never what was pressed: no key,
// no dial, no count, no sequence. Bosun only reads it (to draw its thumbnail of the module as the module is), and a file that does not parse, or that is too old, is ignored.
struct ModuleView
{
    QString page;  // the page on the keys (a name of the pages file), empty when none
    QString theme; // the page of the theme it belongs to, empty when it belongs to none
    QString mode;  // "pages", "gaming", "screensaver" or "night" (isKnownModuleMode)
    qint64 time = 0; // seconds since 1970, when it was written
    friend bool operator==(const ModuleView &, const ModuleView &) = default;
};

inline constexpr qint64 MaxModuleViewBytes = 4096;
inline constexpr int MaxModuleViewName = 64; // the length of a page name (PagesConfig.h MaxNameLength)
// A state older than this is not what the module shows now (galleond writes it again before, see ModuleViewPublisher::HeartbeatSeconds).
inline constexpr qint64 ModuleViewMaxAgeSeconds = 60;

[[nodiscard]] bool isKnownModuleMode(const QString &mode);
[[nodiscard]] QByteArray encodeModuleView(const ModuleView &view);
// Strict: exactly the five fields, the right types, a known mode, plain names of a sensible length, a whole time in a sensible range. Anything else is not a state.
[[nodiscard]] std::optional<ModuleView> parseModuleView(const QByteArray &bytes);
// True while `view` was written at most ModuleViewMaxAgeSeconds before `now` (and not in the future by more than a little).
[[nodiscard]] bool isCurrentModuleView(const ModuleView &view, qint64 now);

[[nodiscard]] QString moduleViewPath();
[[nodiscard]] bool writeModuleView(const QString &path, const ModuleView &view);
[[nodiscard]] std::optional<ModuleView> readModuleView(const QString &path);

} // namespace galleond
