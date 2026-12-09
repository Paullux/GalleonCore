// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

#include "ModuleViewPublisher.h"

#include <QDebug>

#include <utility>

namespace galleond {

ModuleViewPublisher::ModuleViewPublisher(Sampler sampler, QString path, Clock clock, QObject *parent)
    : QObject(parent), m_sampler(std::move(sampler)), m_path(std::move(path)), m_clock(std::move(clock))
{
    m_timer.setInterval(SampleIntervalMs);
    connect(&m_timer, &QTimer::timeout, this, &ModuleViewPublisher::tick);
}

void ModuleViewPublisher::tick()
{
    if (!m_sampler)
        return;
    ModuleView view = m_sampler();
    if (!isKnownModuleMode(view.mode))
        return; // never publish a state the reader would refuse
    view.page = view.page.left(MaxModuleViewName);
    view.theme = view.theme.left(MaxModuleViewName);
    const qint64 now = m_clock();
    const bool changed = !m_written || m_written->page != view.page || m_written->theme != view.theme || m_written->mode != view.mode;
    if (!changed && now - m_written->time < HeartbeatSeconds)
        return;
    view.time = now;
    if (!writeModuleView(m_path, view)) {
        qWarning() << "galleond: cannot write" << m_path;
        return; // tried again at the next look
    }
    m_written = view;
}

} // namespace galleond
