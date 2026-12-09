// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

#include "ModuleViewStore.h"

#include <QDateTime>

#include <utility>

namespace bosun {

ModuleViewStore::ModuleViewStore(QString path, Clock clock, QObject *parent)
    : QObject(parent), m_path(std::move(path)), m_clock(clock ? std::move(clock) : Clock([] { return QDateTime::currentSecsSinceEpoch(); }))
{
    if (m_path.isEmpty())
        return; // a preview run or a test without the file: nothing is known
    m_watcher = std::make_unique<galleond::ReplacedFileWatcher>(m_path, this);
    connect(m_watcher.get(), &galleond::ReplacedFileWatcher::maybeChanged, this, &ModuleViewStore::refresh);
    m_age.setInterval(10000); // the heartbeat of galleond is 15 s: a state older than a minute is gone stale
    connect(&m_age, &QTimer::timeout, this, &ModuleViewStore::refresh);
    m_age.start();
    refresh();
}

void ModuleViewStore::refresh()
{
    std::optional<galleond::ModuleView> now;
    if (!m_path.isEmpty()) {
        const auto read = galleond::readModuleView(m_path);
        if (read && galleond::isCurrentModuleView(*read, m_clock()))
            now = read;
    }
    // `time` alone (the heartbeat) is not a change for the window.
    const bool same = now.has_value() == m_current.has_value()
        && (!now || (now->page == m_current->page && now->theme == m_current->theme && now->mode == m_current->mode));
    m_current = now;
    if (!same)
        Q_EMIT changed();
}

} // namespace bosun
