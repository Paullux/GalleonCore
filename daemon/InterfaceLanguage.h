// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QDateTime>
#include <QElapsedTimer>
#include <QString>
#include <QStringList>

#include <cstdint>
#include <functional>

namespace galleond {

// The language of the few words that galleond writes itself on the module's screen (the name of the level: "Volume", "Brightness"). galleond installs no
// translator and has no window: it learns the language from the one place where the person chose it, the interface language of Bosun (`interface/language` in
// bosun.conf, "system" or one of the four languages the application ships). It only READS that file, never writes it, and trusts nothing in it: a file that is too
// large, unreadable, or says anything but one of the four codes gives the language of the system, and a system language that is not shipped gives English.
// Everything that decides is pure and tested without a file or a desktop; only the last class reads.
inline constexpr qint64 MaxInterfaceSettingsBytes = 65536; // 64 KiB

enum class LevelKind : std::uint8_t { Volume, Brightness };

// The language to use: the preference when it is one of en, fr, de, es; otherwise the first of `systemLanguages` (BCP 47 names such as "fr-FR", "de_AT") whose
// first part is one of the four; otherwise "en". Pure.
[[nodiscard]] QString interfaceLanguage(const QString &preference, const QStringList &systemLanguages);
// The name of a level in a language (any other language gives the English name). Pure.
[[nodiscard]] QString levelLabel(LevelKind kind, const QString &language);

// The value of `language` in the `[interface]` section of the text of an INI file, or empty. Pure.
[[nodiscard]] QString preferenceInText(const QString &text);
// ~/.config/galleoncore/bosun.conf (the same file Bosun writes).
[[nodiscard]] QString interfaceSettingsPath();
// The saved preference as written in the file, or empty when the file is missing, too large or has no such key (the value is checked by interfaceLanguage).
[[nodiscard]] QString readInterfacePreference(const QString &path);

// The language now, looked up again only when the file changed (size or date), so that asking for it at every turn of a dial costs one look at the file's date.
// A change made in Bosun is therefore followed without restarting galleond (and the file, at most 64 KiB, is read again anyway every two seconds at most).
class InterfaceLanguageSource
{
public:
    using SystemLanguages = std::function<QStringList()>;
    // `systemLanguages` is for the tests; the default is the language of the system (QLocale::system().uiLanguages()).
    explicit InterfaceLanguageSource(QString path, SystemLanguages systemLanguages = {});
    [[nodiscard]] QString language();
    static constexpr int RefreshMs = 2000;

private:
    QString m_path;
    SystemLanguages m_systemLanguages;
    qint64 m_size = -1;
    QDateTime m_modified;
    QString m_preference;
    bool m_read = false;
    QElapsedTimer m_sinceRead; // the file is read again at least every RefreshMs: a size and a date alone could miss two writes within one tick of the file system's clock
};

} // namespace galleond
