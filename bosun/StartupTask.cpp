// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

#include "StartupTask.h"

namespace bosun {

std::optional<StartupTaskState> startupTaskStateFromCode(int code)
{
    switch (code) {
    case 0: return StartupTaskState::Disabled;
    case 1: return StartupTaskState::DisabledByUser;
    case 2: return StartupTaskState::Enabled;
    case 3: return StartupTaskState::DisabledByPolicy;
    case 4: return StartupTaskState::EnabledByPolicy;
    default: return std::nullopt;
    }
}

bool startsAtSignIn(StartupTaskState state)
{
    return state == StartupTaskState::Enabled || state == StartupTaskState::EnabledByPolicy;
}

bool mayRequest(StartupTaskState state, bool enable)
{
    if (enable)
        return state == StartupTaskState::Disabled;
    return state == StartupTaskState::Enabled;
}

bool shouldFollowWithBosunTask(StartupTaskState daemonAfter, StartupTaskState bosunNow, bool enable)
{
    return startsAtSignIn(daemonAfter) == enable && mayRequest(bosunNow, enable);
}

} // namespace bosun
