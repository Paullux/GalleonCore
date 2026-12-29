// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

#include "KdeMonitorDevice.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusVariant>
#include <QGuiApplication>
#include <QRegularExpression>
#include <QScreen>
#include <QStringList>

namespace galleond {

namespace {

constexpr int kCallTimeoutMs = 2000; // a call to the service: it answers in a few milliseconds (measured), never the long wait of the default
constexpr int kMaxDisplays = 16;
constexpr int kMaxLabelLength = 256;
constexpr int kMaxRange = 1'000'000; // the service gives 10000; anything far beyond is not a brightness range
constexpr QLatin1String kRootPath("/org/kde/ScreenBrightness");
constexpr QLatin1String kDisplayInterface("org.kde.ScreenBrightness.Display");
constexpr QLatin1String kRootInterface("org.kde.ScreenBrightness");

// "make model" compared without case or repeated spaces.
QString folded(const QString &text)
{
    return text.simplified().toCaseFolded();
}

// One property of the service; the reason (the bus error's name, which carries no path and no serial number) in `problem` when it did not answer.
std::optional<QVariant> getProperty(const QString &service, const QString &path, const QString &interface, const QString &name, QString &problem)
{
    QDBusMessage message = QDBusMessage::createMethodCall(service, path, QStringLiteral("org.freedesktop.DBus.Properties"), QStringLiteral("Get"));
    message << interface << name;
    const QDBusMessage reply = QDBusConnection::sessionBus().call(message, QDBus::Block, kCallTimeoutMs);
    if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().size() != 1) {
        problem = QStringLiteral("reading %1 failed (%2)").arg(name, reply.errorName().isEmpty() ? QStringLiteral("no answer") : reply.errorName());
        return std::nullopt;
    }
    return reply.arguments().constFirst().value<QDBusVariant>().variant();
}

std::optional<int> getInt(const QString &service, const QString &path, const QString &name, QString &problem)
{
    const std::optional<QVariant> value = getProperty(service, path, kDisplayInterface, name, problem);
    if (!value)
        return std::nullopt;
    if (value->typeId() != QMetaType::Int) {
        problem = QStringLiteral("%1 is not an integer").arg(name);
        return std::nullopt;
    }
    return value->toInt();
}

} // namespace

bool isDisplayName(const QString &name)
{
    static const QRegularExpression valid(QStringLiteral("^[A-Za-z0-9_]{1,64}$"));
    return valid.match(name).hasMatch();
}

std::optional<QString> chooseKdeDisplay(const QList<KdeDisplay> &displays, const ScreenIdentity &main)
{
    const QString model = folded(main.model);
    QList<QString> matches;
    if (!model.isEmpty()) {
        for (const KdeDisplay &display : displays) {
            const QString label = folded(display.label);
            if (label.contains(model))
                matches.append(display.name);
        }
    }
    if (matches.size() == 1)
        return matches.constFirst();
    if (matches.isEmpty() && main.onlyScreen && displays.size() == 1)
        return displays.constFirst().name;
    return std::nullopt;
}

KdeMonitorDevice::KdeMonitorDevice(ScreenIdentity main, QString service)
    : m_main(std::move(main)), m_service(std::move(service))
{
}

std::optional<KdeMonitorDevice::Range> KdeMonitorDevice::mainRange()
{
    m_problem.clear();
    const std::optional<QVariant> names = getProperty(m_service, kRootPath, kRootInterface, QStringLiteral("DisplaysDBusNames"), m_problem);
    if (!names)
        return std::nullopt;
    const auto given = qdbus_cast<QStringList>(*names);
    QList<KdeDisplay> displays;
    for (const QString &name : given) {
        if (displays.size() >= kMaxDisplays)
            break;
        if (!isDisplayName(name))
            continue; // from outside: not turned into an object path
        QString ignored;
        const std::optional<QVariant> label = getProperty(m_service, QString(kRootPath) + QLatin1Char('/') + name, kDisplayInterface, QStringLiteral("Label"), ignored);
        displays.append({name, label ? label->toString().left(kMaxLabelLength) : QString()});
    }
    const std::optional<QString> chosen = chooseKdeDisplay(displays, m_main);
    if (!chosen) {
        m_problem = QStringLiteral("no display of the service can be told to be the main screen (%1 displays)").arg(displays.size());
        return std::nullopt;
    }
    const QString path = QString(kRootPath) + QLatin1Char('/') + *chosen;
    const std::optional<int> value = getInt(m_service, path, QStringLiteral("Brightness"), m_problem);
    const std::optional<int> maximum = value ? getInt(m_service, path, QStringLiteral("MaxBrightness"), m_problem) : std::nullopt;
    if (!value || !maximum)
        return std::nullopt;
    if (*maximum <= 0 || *maximum > kMaxRange || *value < 0 || *value > *maximum) {
        m_problem = QStringLiteral("the service gave a brightness of %1 in a range of 0 to %2").arg(*value).arg(*maximum);
        return std::nullopt;
    }
    return Range{*chosen, *value, *maximum};
}

std::optional<int> KdeMonitorDevice::readPercent()
{
    const std::optional<Range> range = mainRange();
    return range ? percentOfRaw(range->value, range->maximum) : std::nullopt;
}

bool KdeMonitorDevice::writePercent(int percent)
{
    const std::optional<Range> range = mainRange();
    if (!range)
        return false;
    const std::optional<int> raw = rawOfPercent(percent, range->maximum);
    if (!raw) {
        m_problem = QStringLiteral("no raw value for %1 %").arg(percent);
        return false;
    }
    // SetBrightness(value, flags): the flags are not known (the interface says only "u"), so none are given.
    QDBusMessage message = QDBusMessage::createMethodCall(m_service, QString(kRootPath) + QLatin1Char('/') + range->name, kDisplayInterface, QStringLiteral("SetBrightness"));
    message << *raw << 0U;
    const QDBusMessage reply = QDBusConnection::sessionBus().call(message, QDBus::Block, kCallTimeoutMs);
    if (reply.type() != QDBusMessage::ReplyMessage) {
        m_problem = QStringLiteral("SetBrightness failed (%1)").arg(reply.errorName().isEmpty() ? QStringLiteral("no answer") : reply.errorName());
        return false;
    }
    return true;
}

// Taken on the main thread, where galleond makes its devices: Qt's screens are read here and never from the thread of the link. If the main screen changes while
// galleond runs, the device keeps the one it had (restart galleond).
std::unique_ptr<MonitorDevice> createMainMonitor()
{
    ScreenIdentity identity;
    if (const QScreen *screen = QGuiApplication::primaryScreen()) {
        identity.manufacturer = screen->manufacturer();
        identity.model = screen->model();
        identity.onlyScreen = QGuiApplication::screens().size() == 1;
    }
    return std::make_unique<KdeMonitorDevice>(identity);
}

} // namespace galleond
