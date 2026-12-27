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

constexpr int Version = 2;
constexpr int VersionWithoutRightMode = 1;

void explain(QString *why, const QString &reason)
{
    if (why != nullptr)
        *why = reason;
}

} // namespace

bool dialTurnIsAllowed(const DialActionSettings &settings, int dial, TurnKind kind)
{
    if (kind == TurnKind::Volume && dial == LeftDial)
        return settings.volume;
    if (kind == TurnKind::Seek && dial == RightDial)
        return !settings.brightnessActive();
    return true;
}

QByteArray encodeDialActionSettings(const DialActionSettings &settings)
{
    QJsonObject object;
    object.insert(QStringLiteral("version"), Version);
    object.insert(QStringLiteral("volume"), settings.volume);
    object.insert(QStringLiteral("right"), settings.right == RightDialMode::Brightness ? QStringLiteral("brightness") : QStringLiteral("seek"));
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
    // The version first: it says which keys the file has. Version 1 is the file of before the right dial had a mode.
    const auto version = wholeNumber(object.value(QStringLiteral("version")), VersionWithoutRightMode, Version);
    if (!version) {
        explain(why, QStringLiteral("an unknown version"));
        return std::nullopt;
    }
    const bool withRightMode = *version == Version;
    const QStringList flags = {QStringLiteral("volume"), QStringLiteral("monitor"), QStringLiteral("module"), QStringLiteral("rgb")};
    QStringList keys = QStringList{QStringLiteral("version")} + flags;
    if (withRightMode)
        keys << QStringLiteral("right");
    if (!hasExactlyKeys(object, keys)) {
        explain(why, QStringLiteral("unexpected or missing keys"));
        return std::nullopt;
    }
    for (const QString &flag : flags) {
        if (!object.value(flag).isBool()) {
            explain(why, QStringLiteral("a choice is not true or false"));
            return std::nullopt;
        }
    }
    DialActionSettings settings{.volume = object.value(QStringLiteral("volume")).toBool(),
                                .monitor = object.value(QStringLiteral("monitor")).toBool(),
                                .module = object.value(QStringLiteral("module")).toBool(),
                                .rgb = object.value(QStringLiteral("rgb")).toBool()};
    if (withRightMode) {
        const QJsonValue right = object.value(QStringLiteral("right"));
        if (!right.isString() || (right.toString() != QLatin1String("seek") && right.toString() != QLatin1String("brightness"))) {
            explain(why, QStringLiteral("the right dial mode is not \"seek\" or \"brightness\""));
            return std::nullopt;
        }
        settings.right = right.toString() == QLatin1String("brightness") ? RightDialMode::Brightness : RightDialMode::Seek;
    } else {
        // What a file of version 1 meant: the brightness when a target was ticked, else what the dial always did.
        settings.right = settings.monitor || settings.module || settings.rgb ? RightDialMode::Brightness : RightDialMode::Seek;
    }
    return settings;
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
