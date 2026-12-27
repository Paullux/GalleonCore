// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

#include "InterfaceLanguage.h"

#include <QFile>
#include <QFileInfo>
#include <QLocale>
#include <QStandardPaths>

#include <utility>

namespace galleond {
namespace {

bool shipped(const QString &language)
{
    return language == QLatin1String("en") || language == QLatin1String("fr") || language == QLatin1String("de") || language == QLatin1String("es");
}

} // namespace

QString interfaceLanguage(const QString &preference, const QStringList &systemLanguages)
{
    if (shipped(preference))
        return preference;
    for (const QString &name : systemLanguages) {
        const QString language = name.section(QLatin1Char('-'), 0, 0).section(QLatin1Char('_'), 0, 0).toLower();
        if (shipped(language))
            return language;
    }
    return QStringLiteral("en");
}

QString levelLabel(LevelKind kind, const QString &language)
{
    // The words Bosun's own catalogs use for the same things.
    if (kind == LevelKind::Volume) {
        if (language == QLatin1String("de"))
            return QStringLiteral("Lautstärke");
        if (language == QLatin1String("es"))
            return QStringLiteral("Volumen");
        return QStringLiteral("Volume"); // English and French
    }
    if (language == QLatin1String("fr"))
        return QStringLiteral("Luminosité");
    if (language == QLatin1String("de"))
        return QStringLiteral("Helligkeit");
    if (language == QLatin1String("es"))
        return QStringLiteral("Brillo");
    return QStringLiteral("Brightness");
}

QString preferenceInText(const QString &text)
{
    bool inSection = false;
    for (const QStringView raw : QStringView(text).split(QLatin1Char('\n'))) {
        const QStringView line = raw.trimmed();
        if (line.startsWith(QLatin1Char('['))) {
            inSection = line == QLatin1String("[interface]");
            continue;
        }
        const qsizetype equals = line.indexOf(QLatin1Char('='));
        if (!inSection || equals < 0 || line.first(equals).trimmed() != QLatin1String("language"))
            continue;
        QStringView value = line.mid(equals + 1).trimmed();
        if (value.size() >= 2 && value.startsWith(QLatin1Char('"')) && value.endsWith(QLatin1Char('"')))
            value = value.mid(1, value.size() - 2); // the quotes an INI writer may add
        return value.toString();
    }
    return {};
}

QString interfaceSettingsPath()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + QStringLiteral("/galleoncore/bosun.conf");
}

QString readInterfacePreference(const QString &path)
{
    const QFileInfo info(path);
    if (!info.isFile() || info.size() > MaxInterfaceSettingsBytes)
        return {};
    // Read by hand, one key of one section, rather than with QSettings: that one keeps a copy of a file it has read and checks only the size and the date to
    // know if it changed, so two writes of the same size in one tick of the clock could be missed. Bosun writes `[interface]` and `language=<value>`.
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return {};
    const QByteArray bytes = file.read(MaxInterfaceSettingsBytes + 1);
    if (bytes.size() > MaxInterfaceSettingsBytes)
        return {};
    return preferenceInText(QString::fromUtf8(bytes));
}

InterfaceLanguageSource::InterfaceLanguageSource(QString path, SystemLanguages systemLanguages)
    : m_path(std::move(path)), m_systemLanguages(systemLanguages ? std::move(systemLanguages) : SystemLanguages([] { return QLocale::system().uiLanguages(); }))
{
}

QString InterfaceLanguageSource::language()
{
    const QFileInfo info(m_path);
    const qint64 size = info.exists() ? info.size() : -1;
    const QDateTime modified = info.exists() ? info.lastModified() : QDateTime();
    if (!m_read || size != m_size || modified != m_modified || m_sinceRead.hasExpired(RefreshMs)) {
        m_size = size;
        m_modified = modified;
        m_preference = readInterfacePreference(m_path);
        m_read = true;
        m_sinceRead.start();
    }
    return interfaceLanguage(m_preference, m_systemLanguages());
}

} // namespace galleond
