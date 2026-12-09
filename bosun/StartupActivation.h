// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

namespace bosun {

// Whether Windows started this process because the person turned on "Start with Windows" (the startup task of Bosun in the MSIX manifest). A startup task cannot pass
// `--minimized`, so Bosun asks Windows how it was activated (AppInstance::GetActivatedEventArgs, Windows 10 1809 and later) and then stays in the notification area.
// False on every other system, outside the package, for any other kind of activation, and when Windows does not answer: the window is then shown as usual.
[[nodiscard]] bool launchedByStartupTask();

} // namespace bosun
