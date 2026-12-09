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
            if (enable) {
                stage = "RequestEnableAsync";
                return task.RequestEnableAsync().get();
            }
            stage = "Disable";
            task.Disable();
            stage = "State";
            return task.State();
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
