// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

#include "StartupBackend.h"

#include "PackageIdentity.h"

#include <QtGlobal>

#ifdef Q_OS_WIN
#include <winrt/Windows.ApplicationModel.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/base.h>

#include <thread>
#endif

namespace bosun {

#ifdef Q_OS_WIN
namespace {

// The task declared in tools/packaging/windows/msix/AppxManifest.xml.in (windows.startupTask of the application Galleond).
constexpr wchar_t DaemonTaskId[] = L"GalleonCoreDaemon";
// The second task of the same manifest (windows.startupTask of the application Bosun): it starts Bosun, which then stays in the notification area.
constexpr wchar_t BosunTaskId[] = L"GalleonCoreBosun";

// Changes Bosun's own task like the daemon's, when shouldFollowWithBosunTask says so. A refusal of Windows is thrown like any other (and shown with the stage that failed).
void followWithBosunTask(StartupTaskState daemonAfter, bool enable, const char *&stage)
{
    namespace am = winrt::Windows::ApplicationModel;
    stage = "GetAsync(Bosun)";
    const am::StartupTask task = am::StartupTask::GetAsync(BosunTaskId).get();
    const std::optional<StartupTaskState> now = startupTaskStateFromCode(static_cast<int>(task.State()));
    if (!now || !shouldFollowWithBosunTask(daemonAfter, *now, enable))
        return; // not known, or fixed by the person or the administrator in Windows Settings: left as it is
    if (enable) {
        stage = "RequestEnableAsync(Bosun)";
        task.RequestEnableAsync().get();
    } else {
        stage = "Disable(Bosun)";
        task.Disable();
    }
}

// The calls of Windows wait for an asynchronous answer. They are made on a thread of their own, in a multithreaded apartment, which is joined at once: the window thread
// (a single-threaded apartment) must not wait on them itself.
template <typename Call>
std::optional<StartupTaskState> onOwnThread(Call call, QString &failure)
{
    std::optional<StartupTaskState> answer;
    failure.clear();
    const char *stage = ""; // the call of Windows in progress, kept so that a refusal says which one it was
    std::thread worker([&answer, &call, &failure, &stage] {
        try {
            winrt::init_apartment(winrt::apartment_type::multi_threaded);
            const int code = static_cast<int>(call(stage));
            answer = startupTaskStateFromCode(code);
            if (!answer)
                failure = QStringLiteral("unknown state %1").arg(code);
        } catch (const winrt::hresult_error &error) {
            answer.reset(); // Windows refused or did not answer: nothing is shown that is not known, but the code is kept
            failure = QStringLiteral("%1: 0x%2 %3").arg(QLatin1String(stage)).arg(static_cast<quint32>(error.code().value), 8, 16, QLatin1Char('0')).arg(QString::fromWCharArray(error.message().c_str()).trimmed());
        }
    });
    worker.join();
    return answer;
}

class PackagedStartup final : public StartupBackend
{
public:
    std::optional<StartupTaskState> read() override
    {
        return onOwnThread([](const char *&stage) {
            using namespace winrt::Windows::ApplicationModel;
            stage = "GetAsync";
            const StartupTask task = StartupTask::GetAsync(DaemonTaskId).get();
            stage = "State";
            return task.State();
        }, m_failure);
    }

    std::optional<StartupTaskState> request(bool enable) override
    {
        return onOwnThread([enable](const char *&stage) {
            using namespace winrt::Windows::ApplicationModel;
            stage = "GetAsync";
            const StartupTask task = StartupTask::GetAsync(DaemonTaskId).get();
            stage = enable ? "RequestEnableAsync" : "Disable";
            const auto after = enable ? task.RequestEnableAsync().get() : (task.Disable(), task.State());
            const std::optional<bosun::StartupTaskState> known = bosun::startupTaskStateFromCode(static_cast<int>(after));
            if (known)
                followWithBosunTask(*known, enable, stage);
            stage = "State";
            return after;
        }, m_failure);
    }

    [[nodiscard]] QString failure() const override { return m_failure; }

private:
    QString m_failure;
};

} // namespace
#endif

std::unique_ptr<StartupBackend> startupBackendForThisSystem()
{
#ifdef Q_OS_WIN
    if (runsInWindowsPackage())
        return std::make_unique<PackagedStartup>();
#endif
    return nullptr;
}

} // namespace bosun
