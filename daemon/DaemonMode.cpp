// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

#include "DaemonMode.h"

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

QByteArray encodeKeyboardOnly(bool keyboardOnly)
{
    QJsonObject object;
    object.insert(QStringLiteral("version"), Version);
    object.insert(QStringLiteral("keyboardOnly"), keyboardOnly);
    return QJsonDocument(object).toJson(QJsonDocument::Indented);
}

std::optional<bool> parseKeyboardOnly(const QByteArray &bytes, QString *why)
{
    if (bytes.isEmpty() || bytes.size() > MaxDaemonModeBytes) {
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
    if (!hasExactlyKeys(object, {QStringLiteral("version"), QStringLiteral("keyboardOnly")})) {
        explain(why, QStringLiteral("unexpected or missing keys"));
        return std::nullopt;
    }
    if (wholeNumber(object.value(QStringLiteral("version")), Version, Version) != Version) {
        explain(why, QStringLiteral("an unknown version"));
        return std::nullopt;
    }
    if (!object.value(QStringLiteral("keyboardOnly")).isBool()) {
        explain(why, QStringLiteral("keyboardOnly is not true or false"));
        return std::nullopt;
    }
    return object.value(QStringLiteral("keyboardOnly")).toBool();
}

QString keyboardOnlyPath()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + QStringLiteral("/galleoncore/keyboard-only.json");
}

bool writeKeyboardOnly(const QString &path, bool keyboardOnly)
{
    return writeFileAtomically(path, encodeKeyboardOnly(keyboardOnly));
}

std::optional<bool> readKeyboardOnly(const QString &path, QString *why)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        explain(why, QStringLiteral("the file cannot be opened"));
        return std::nullopt;
    }
    return parseKeyboardOnly(file.read(MaxDaemonModeBytes + 1), why);
}

bool keyboardOnlyChosen(bool optionGiven, bool moduleToolAsked, std::optional<bool> saved)
{
    return optionGiven || (!moduleToolAsked && saved.value_or(false));
}

} // namespace galleond
