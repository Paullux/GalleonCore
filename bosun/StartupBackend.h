// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "StartupTask.h"

#include <QString>

#include <memory>
#include <optional>

namespace bosun {

// What Windows says about the startup task, and the request to change it. Synchronous: a call is short (it asks the package manager) and is made from the window thread, on
// a click. nullopt means "Windows did not answer" (an error, or a state that is not documented); the caller then shows nothing it does not know.
class StartupBackend
{
public:
    StartupBackend() = default;
    StartupBackend(const StartupBackend &) = delete;
    StartupBackend &operator=(const StartupBackend &) = delete;
    virtual ~StartupBackend() = default;

    [[nodiscard]] virtual std::optional<StartupTaskState> read() = 0;
    // Turns the task on (enable) or off, and returns the state that Windows reports afterwards.
    [[nodiscard]] virtual std::optional<StartupTaskState> request(bool enable) = 0;
    // Why the last call got no answer, for the person and for a bug report: the code Windows gave and its words ("" when it did not fail). Nothing personal is in it.
    [[nodiscard]] virtual QString failure() const { return {}; }
};

// The backend of this system, or nullptr where there is none: only a Windows process that runs from the MSIX package has a startup task (the classic Setup writes its own entries
// at sign-in, and the native Linux packages use the systemd user service).
[[nodiscard]] std::unique_ptr<StartupBackend> startupBackendForThisSystem();

} // namespace bosun
