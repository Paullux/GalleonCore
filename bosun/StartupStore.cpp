// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

#include "StartupStore.h"

#include <utility>

namespace bosun {

StartupStore::StartupStore(std::unique_ptr<StartupBackend> backend, QObject *parent) : QObject(parent), m_backend(std::move(backend))
{
    if (m_backend)
        m_state = m_backend->read();
}

bool StartupStore::locked() const
{
    if (!m_state)
        return true; // Windows did not say: nothing is offered that is not known
    return *m_state != StartupTaskState::Disabled && *m_state != StartupTaskState::Enabled;
}

QString StartupStore::reason() const
{
    if (!m_state)
        return tr("Windows did not answer about the startup task.");
    switch (*m_state) {
    case StartupTaskState::DisabledByUser:
        return tr("You turned it off in Windows Settings, Apps, Startup: turn it on there.");
    case StartupTaskState::DisabledByPolicy:
        return tr("An administrator policy forbids it.");
    case StartupTaskState::EnabledByPolicy:
        return tr("An administrator policy turns it on.");
    case StartupTaskState::Disabled:
    case StartupTaskState::Enabled:
        break;
    }
    return {};
}

QString StartupStore::setEnabled(bool enable)
{
    if (!m_backend)
        return tr("This is not available on this system.");
    if (m_state && enabled() == enable)
        return {};
    if (!m_state || !mayRequest(*m_state, enable))
        return reason();
    const std::optional<StartupTaskState> after = m_backend->request(enable);
    m_state = after;
    Q_EMIT changed();
    if (!after)
        return tr("Windows did not answer about the startup task.");
    if (startsAtSignIn(*after) != enable)
        return reason().isEmpty() ? tr("Windows did not change the startup task.") : reason();
    return {};
}

} // namespace bosun
