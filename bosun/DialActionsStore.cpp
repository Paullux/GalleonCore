// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

#include "DialActionsStore.h"

#include "DialActionsSummary.h"

#include <utility>

namespace bosun {

DialActionsStore::DialActionsStore(QString path, QObject *parent) : QObject(parent), m_path(std::move(path))
{
    if (m_path.isEmpty())
        return;
    if (const auto stored = galleond::readDialActionSettings(m_path))
        m_settings = *stored;
}

QString DialActionsStore::summary() const
{
#ifdef Q_OS_WIN
    constexpr bool windows = true; // the Monitor Configuration API (daemon/WindowsMonitorDevice.cpp)
#else
    constexpr bool windows = false; // KDE Plasma's brightness service (daemon/KdeMonitorDevice.cpp); no backend elsewhere yet
#endif
    return dialActionsSummary(m_settings, mainScreenBrightnessApplied(windows, qEnvironmentVariable("XDG_CURRENT_DESKTOP")));
}

QString DialActionsStore::commit(const galleond::DialActionSettings &next)
{
    if (next == m_settings)
        return {};
    m_settings = next;
    Q_EMIT changed();
    if (m_path.isEmpty())
        return {};
    return galleond::writeDialActionSettings(m_path, next) ? QString() : tr("The choices for the dials could not be saved.");
}

QString DialActionsStore::setVolume(bool on)
{
    galleond::DialActionSettings next = m_settings;
    next.volume = on;
    return commit(next);
}

QString DialActionsStore::setRightBrightness(bool brightness)
{
    galleond::DialActionSettings next = m_settings;
    next.right = brightness ? galleond::RightDialMode::Brightness : galleond::RightDialMode::Seek;
    return commit(next);
}

QString DialActionsStore::setMonitor(bool on)
{
    galleond::DialActionSettings next = m_settings;
    next.monitor = on;
    return commit(next);
}

QString DialActionsStore::setModule(bool on)
{
    galleond::DialActionSettings next = m_settings;
    next.module = on;
    return commit(next);
}

QString DialActionsStore::setRgb(bool on)
{
    galleond::DialActionSettings next = m_settings;
    next.rgb = on;
    return commit(next);
}

} // namespace bosun
