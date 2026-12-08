// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

#include "ScreensaverActivityWake.h"

#include <QDebug>

#include <utility>

namespace galleond {

ScreensaverActivityWake::ScreensaverActivityWake(InputActivitySource &source, std::function<bool()> follows, QObject *parent)
    : QObject(parent), m_source(source), m_follows(std::move(follows))
{
    connect(&m_source, &InputActivitySource::activity, this, &ScreensaverActivityWake::wakeRequested);
    connect(&m_source, &InputActivitySource::unavailable, this,
            [] { qWarning() << "galleond: the system says nothing of the activity of the person: the keyboard that follows the screensaver does not end it at the first action"; });
}

void ScreensaverActivityWake::setScreensaverActive(bool active)
{
    if (active && m_follows && m_follows()) {
        if (!m_source.watching())
            m_source.start();
    } else {
        m_source.stop();
    }
}

} // namespace galleond
