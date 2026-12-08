// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "StartupBackend.h"

#include <QObject>
#include <QString>

#include <memory>
#include <optional>

namespace bosun {

// "Start with Windows", as the window holds it. It exists only for the MSIX package (the backend is null elsewhere: `available` is false and the window shows nothing). The state is
// always shown: the choice is off until the person turns it on here, and it is Windows that keeps it. When Windows or the administrator has the last word (the person turned the task
// off in Windows Settings, or a policy decides), the store says so instead of pretending: the window then points to Windows Settings, Apps, Startup.
//
// It only starts galleond (the program that drives the keyboard and the module) when signing in. It reads nothing about the keyboard and the key presses.
class StartupStore : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool available READ available CONSTANT)
    Q_PROPERTY(bool enabled READ enabled NOTIFY changed)       // galleond starts when signing in
    Q_PROPERTY(bool locked READ locked NOTIFY changed)         // Windows or the administrator has the last word: the window cannot change it
    Q_PROPERTY(QString reason READ reason NOTIFY changed)      // why it is locked, in a sentence; empty when it is not

public:
    explicit StartupStore(std::unique_ptr<StartupBackend> backend = nullptr, QObject *parent = nullptr);

    [[nodiscard]] bool available() const { return m_backend != nullptr; }
    [[nodiscard]] bool enabled() const { return m_state && startsAtSignIn(*m_state); }
    [[nodiscard]] bool locked() const;
    [[nodiscard]] QString reason() const;

    // "" when done, else why not (the state shown is always the one that Windows reports).
    Q_INVOKABLE [[nodiscard]] QString setEnabled(bool enable);

Q_SIGNALS:
    void changed();

private:
    [[nodiscard]] QString unanswered() const;
    std::unique_ptr<StartupBackend> m_backend;
    std::optional<StartupTaskState> m_state;
};

} // namespace bosun
