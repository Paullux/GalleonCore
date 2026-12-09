// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later
#include "StartupActivation.h"

#include "PackageIdentity.h"

#include <QtGlobal>

#ifdef Q_OS_WIN
#include <winrt/Windows.ApplicationModel.Activation.h>
#include <winrt/Windows.ApplicationModel.h>
#include <winrt/base.h>
#endif

namespace bosun {

bool launchedByStartupTask()
{
#ifdef Q_OS_WIN
    if (!runsInWindowsPackage())
        return false;
    try {
        namespace am = winrt::Windows::ApplicationModel;
        const auto arguments = am::AppInstance::GetActivatedEventArgs();
        return arguments && arguments.Kind() == am::Activation::ActivationKind::StartupTask;
    } catch (const winrt::hresult_error &) {
        return false; // Windows did not answer: show the window, as for any other start
    }
#else
    return false;
#endif
}

} // namespace bosun
