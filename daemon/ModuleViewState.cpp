// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

#include "ModuleViewState.h"

#include "AtomicFile.h"

#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>
#include <QStringList>

#include <algorithm>
#include <cmath>

namespace galleond {
namespace {

constexpr int Version = 1;
constexpr qint64 FutureSlackSeconds = 5;

bool plainName(const QString &text)
{
    return text.size() <= MaxModuleViewName && std::ranges::all_of(text, [](QChar c) { return c.unicode() >= 0x20 && c.unicode() != 0x7f; });
}

} // namespace

bool isKnownModuleMode(const QString &mode)
{
    static const QStringList known = {QStringLiteral("pages"), QStringLiteral("gaming"), QStringLiteral("screensaver"), QStringLiteral("night")};
    return known.contains(mode);
}

QByteArray encodeModuleView(const ModuleView &view)
{
    QJsonObject object;
    object.insert(QStringLiteral("version"), Version);
    object.insert(QStringLiteral("page"), view.page.left(MaxModuleViewName));
    object.insert(QStringLiteral("theme"), view.theme.left(MaxModuleViewName));
    object.insert(QStringLiteral("mode"), view.mode);
    object.insert(QStringLiteral("time"), view.time);
    return QJsonDocument(object).toJson(QJsonDocument::Compact) + '\n';
}

std::optional<ModuleView> parseModuleView(const QByteArray &bytes)
{
    if (bytes.isEmpty() || bytes.size() > MaxModuleViewBytes)
        return std::nullopt;
    QJsonParseError error{};
    const QJsonDocument document = QJsonDocument::fromJson(bytes, &error);
    if (error.error != QJsonParseError::NoError || !document.isObject())
        return std::nullopt;
    const QJsonObject object = document.object();
    if (object.size() != 5)
        return std::nullopt;
    const QJsonValue version = object.value(QStringLiteral("version"));
    const QJsonValue page = object.value(QStringLiteral("page"));
    const QJsonValue theme = object.value(QStringLiteral("theme"));
    const QJsonValue mode = object.value(QStringLiteral("mode"));
    const QJsonValue time = object.value(QStringLiteral("time"));
    if (!version.isDouble() || version.toDouble() != Version || !page.isString() || !theme.isString() || !mode.isString() || !time.isDouble())
        return std::nullopt;
    const double seconds = time.toDouble();
    // A time past year 3000 is not a time; a whole number keeps it exact in a JSON double.
    if (!std::isfinite(seconds) || seconds < 0 || seconds > 32503680000.0 || seconds != std::floor(seconds))
        return std::nullopt;
    if (!isKnownModuleMode(mode.toString()) || !plainName(page.toString()) || !plainName(theme.toString()))
        return std::nullopt;
    return ModuleView{.page = page.toString(), .theme = theme.toString(), .mode = mode.toString(), .time = static_cast<qint64>(seconds)};
}

bool isCurrentModuleView(const ModuleView &view, qint64 now)
{
    return view.time <= now + FutureSlackSeconds && now - view.time <= ModuleViewMaxAgeSeconds;
}

QString moduleViewPath()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + QStringLiteral("/galleoncore/module-view.json");
}

bool writeModuleView(const QString &path, const ModuleView &view)
{
    return writeFileAtomically(path, encodeModuleView(view));
}

std::optional<ModuleView> readModuleView(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return std::nullopt;
    return parseModuleView(file.read(MaxModuleViewBytes + 1));
}

} // namespace galleond
