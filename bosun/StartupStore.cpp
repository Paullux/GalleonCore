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

// The sentence of a call that got no answer, followed by what Windows said (its code and words) so that a failure can be told apart and reported.
QString StartupStore::unanswered() const
{
    const QString why = m_backend ? m_backend->failure() : QString();
    return why.isEmpty() ? tr("Windows did not answer about the startup task.") : tr("Windows did not answer about the startup task.") + QStringLiteral(" (") + why + QLatin1Char(')');
}

QString StartupStore::reason() const
{
    if (!m_state)
        return unanswered();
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
        return unanswered();
    if (startsAtSignIn(*after) != enable)
        return reason().isEmpty() ? tr("Windows did not change the startup task.") : reason();
    return {};
}

} // namespace bosun
