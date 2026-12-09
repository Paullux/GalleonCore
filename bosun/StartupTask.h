// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <optional>

namespace bosun {

// "Start with Windows" for the MSIX package: the startup task of galleond (`GalleonCoreDaemon`, declared in the manifest, off by default). Only the decisions are here, pure,
// so that they are tested without Windows; the calls of Windows are in StartupBackend.cpp.
//
// The values are those of Windows.ApplicationModel.StartupTaskState (documented by Microsoft): 0 Disabled, 1 DisabledByUser, 2 Enabled, 3 DisabledByPolicy, 4 EnabledByPolicy.
enum class StartupTaskState : unsigned char {
    Disabled,        // off, and the application may turn it on
    DisabledByUser,  // the person turned it off in Windows Settings: only the person can turn it on again there
    Enabled,         // on
    DisabledByPolicy, // off, and the administrator forbids it
    EnabledByPolicy,  // on, and the administrator forces it
};

// nullopt for a code that Windows does not document: an unknown state is never guessed.
[[nodiscard]] std::optional<StartupTaskState> startupTaskStateFromCode(int code);

[[nodiscard]] bool startsAtSignIn(StartupTaskState state);

// Whether the application may ask Windows for this change: it may turn on only a task that is Disabled, and turn off a task that it may change (Enabled or Disabled). A task
// turned off by the person or by the policy, and one that the policy forces on, are for Windows Settings or the administrator.
[[nodiscard]] bool mayRequest(StartupTaskState state, bool enable);

// "Start with Windows" turns two tasks on together: the daemon's (the one whose state Bosun shows) and Bosun's own (its icon in the notification area). Once the daemon's task
// has the state that was asked for, the second one is changed too, unless the person or the administrator fixed it in Windows Settings (then it is left as it is).
[[nodiscard]] bool shouldFollowWithBosunTask(StartupTaskState daemonAfter, StartupTaskState bosunNow, bool enable);

} // namespace bosun
