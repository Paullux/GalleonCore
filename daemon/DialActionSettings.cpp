// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

#include "DialActionSettings.h"

#include "AtomicFile.h"
#include "StrictJson.h"

#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>

namespace galleond {
namespace {

constexpr int Version = 1;

void explain(QString *why, const QString &reason)
{
    if (why != nullptr)
        *why = reason;
}

} // namespace

bool dialTurnIsAllowed(const DialActionSettings &settings, int dial, bool changesVolume)
{
    return !changesVolume || dial != LeftDial || settings.volume;
}

QByteArray encodeDialActionSettings(const DialActionSettings &settings)
{
    QJsonObject object;
    object.insert(QStringLiteral("version"), Version);
    object.insert(QStringLiteral("volume"), settings.volume);
    object.insert(QStringLiteral("monitor"), settings.monitor);
    object.insert(QStringLiteral("module"), settings.module);
    object.insert(QStringLiteral("rgb"), settings.rgb);
    return QJsonDocument(object).toJson(QJsonDocument::Indented);
}

std::optional<DialActionSettings> parseDialActionSettings(const QByteArray &bytes, QString *why)
{
    if (bytes.isEmpty() || bytes.size() > MaxDialActionSettingsBytes) {
        explain(why, QStringLiteral("the file is empty or too large"));
        return std::nullopt;
    }
    QJsonParseError error{};
    const QJsonDocument document = QJsonDocument::fromJson(bytes, &error);
    if (error.error != QJsonParseError::NoError || !document.isObject()) {
        explain(why, QStringLiteral("not a JSON object"));
        return std::nullopt;
    }
    const QJsonObject object = document.object();
    if (wholeNumber(object.value(QStringLiteral("version")), Version, Version) != Version) {
        explain(why, QStringLiteral("an unknown version"));
        return std::nullopt;
    }
    const QStringList flags = {QStringLiteral("volume"), QStringLiteral("monitor"), QStringLiteral("module"), QStringLiteral("rgb")};
    if (!hasExactlyKeys(object, QStringList{QStringLiteral("version")} + flags)) {
        explain(why, QStringLiteral("unexpected or missing keys"));
        return std::nullopt;
    }
    for (const QString &flag : flags) {
        if (!object.value(flag).isBool()) {
            explain(why, QStringLiteral("a choice is not true or false"));
            return std::nullopt;
        }
    }
    return DialActionSettings{.volume = object.value(QStringLiteral("volume")).toBool(),
                              .monitor = object.value(QStringLiteral("monitor")).toBool(),
                              .module = object.value(QStringLiteral("module")).toBool(),
                              .rgb = object.value(QStringLiteral("rgb")).toBool()};
}

QString dialActionSettingsPath()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + QStringLiteral("/galleoncore/dial-actions.json");
}

bool writeDialActionSettings(const QString &path, const DialActionSettings &settings)
{
    return writeFileAtomically(path, encodeDialActionSettings(settings));
}

std::optional<DialActionSettings> readDialActionSettings(const QString &path, QString *why)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        explain(why, QStringLiteral("the file cannot be opened"));
        return std::nullopt;
    }
    return parseDialActionSettings(file.read(MaxDialActionSettingsBytes + 1), why);
}

} // namespace galleond
