// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

// "Start with Windows" of the MSIX package: the decisions on the states of the startup task, and the store that shows what Windows reports and asks it to change. A fake backend stands
// for Windows.
#include "StartupActivation.h"
#include "StartupStore.h"

#include <QSignalSpy>
#include <QTest>

#include <memory>
#include <optional>

using namespace bosun;

namespace {

// Windows, as the tests need it: a state, and what it answers to a request (by default it does what is asked, as Windows does for a task that may be changed).
class FakeWindows final : public StartupBackend
{
public:
    explicit FakeWindows(std::optional<StartupTaskState> state) : m_state(state) {}

    std::optional<StartupTaskState> read() override { return m_state; }
    [[nodiscard]] QString failure() const override { return why; }
    std::optional<StartupTaskState> request(bool enable) override
    {
        ++requests;
        if (!obeys)
            return m_state;
        m_state = enable ? StartupTaskState::Enabled : StartupTaskState::Disabled;
        return m_state;
    }

    int requests = 0;
    bool obeys = true;
    QString why;

private:
    std::optional<StartupTaskState> m_state;
};

} // namespace

class TestStartupStore : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void theCodesOfWindowsAreTheOnesItDocuments_data()
    {
        QTest::addColumn<int>("code");
        QTest::addColumn<bool>("known");
        QTest::newRow("disabled") << 0 << true;
        QTest::newRow("disabled by user") << 1 << true;
        QTest::newRow("enabled") << 2 << true;
        QTest::newRow("disabled by policy") << 3 << true;
        QTest::newRow("enabled by policy") << 4 << true;
        QTest::newRow("negative") << -1 << false;
        QTest::newRow("beyond") << 5 << false;
    }

    void theCodesOfWindowsAreTheOnesItDocuments()
    {
        QFETCH(const int, code);
        QFETCH(const bool, known);
        QCOMPARE(startupTaskStateFromCode(code).has_value(), known);
    }

    void onlyAnEnabledTaskStartsAtSignIn()
    {
        QVERIFY(startsAtSignIn(StartupTaskState::Enabled));
        QVERIFY(startsAtSignIn(StartupTaskState::EnabledByPolicy));
        QVERIFY(!startsAtSignIn(StartupTaskState::Disabled));
        QVERIFY(!startsAtSignIn(StartupTaskState::DisabledByUser));
        QVERIFY(!startsAtSignIn(StartupTaskState::DisabledByPolicy));
    }

    void theApplicationMayChangeOnlyATaskThatIsItsToChange()
    {
        QVERIFY(mayRequest(StartupTaskState::Disabled, true));
        QVERIFY(!mayRequest(StartupTaskState::Disabled, false));
        QVERIFY(mayRequest(StartupTaskState::Enabled, false));
        QVERIFY(!mayRequest(StartupTaskState::Enabled, true));
        for (const StartupTaskState state : {StartupTaskState::DisabledByUser, StartupTaskState::DisabledByPolicy, StartupTaskState::EnabledByPolicy}) {
            QVERIFY(!mayRequest(state, true));
            QVERIFY(!mayRequest(state, false));
        }
    }

    void bosunsOwnTaskFollowsTheDaemonsOnlyWhenItIsTheApplicationsToChange()
    {
        // Turning on: the daemon's task is on, and Bosun's task is off and free: it is turned on too.
        QVERIFY(shouldFollowWithBosunTask(StartupTaskState::Enabled, StartupTaskState::Disabled, true));
        // Turning off: the daemon's task is off, and Bosun's task is on: it is turned off too.
        QVERIFY(shouldFollowWithBosunTask(StartupTaskState::Disabled, StartupTaskState::Enabled, false));
        // The daemon's task did not reach the state that was asked for: Bosun's is left alone.
        QVERIFY(!shouldFollowWithBosunTask(StartupTaskState::Disabled, StartupTaskState::Disabled, true));
        QVERIFY(!shouldFollowWithBosunTask(StartupTaskState::DisabledByUser, StartupTaskState::Disabled, true));
        QVERIFY(!shouldFollowWithBosunTask(StartupTaskState::Enabled, StartupTaskState::Enabled, false));
        // What the person or the administrator fixed for Bosun's task in Windows Settings is respected, either way.
        for (const StartupTaskState state : {StartupTaskState::DisabledByUser, StartupTaskState::DisabledByPolicy, StartupTaskState::EnabledByPolicy}) {
            QVERIFY(!shouldFollowWithBosunTask(StartupTaskState::Enabled, state, true));
            QVERIFY(!shouldFollowWithBosunTask(StartupTaskState::Disabled, state, false));
        }
        // Already in the wanted state: nothing to ask.
        QVERIFY(!shouldFollowWithBosunTask(StartupTaskState::Enabled, StartupTaskState::Enabled, true));
    }

    void bosunIsNotTakenForAStartupTaskActivationOutsideThePackage()
    {
        QVERIFY(!launchedByStartupTask());
    }

    void withoutABackendNothingIsOffered()
    {
        StartupStore store;
        QVERIFY(!store.available());
        QVERIFY(!store.enabled());
        QVERIFY(!store.setEnabled(true).isEmpty());
    }

    void theStateShownIsTheOneWindowsReports()
    {
        const StartupStore off(std::make_unique<FakeWindows>(StartupTaskState::Disabled));
        QVERIFY(off.available());
        QVERIFY(!off.enabled());
        QVERIFY(!off.locked());
        const StartupStore on(std::make_unique<FakeWindows>(StartupTaskState::Enabled));
        QVERIFY(on.enabled());
        QVERIFY(!on.locked());
    }

    void turningItOnAndOffAsksWindowsAndShowsItsAnswer()
    {
        auto windows = std::make_unique<FakeWindows>(StartupTaskState::Disabled);
        const FakeWindows *fake = windows.get();
        StartupStore store(std::move(windows));
        const QSignalSpy spy(&store, &StartupStore::changed);
        QCOMPARE(store.setEnabled(true), QString());
        QVERIFY(store.enabled());
        QCOMPARE(fake->requests, 1);
        QCOMPARE(store.setEnabled(false), QString());
        QVERIFY(!store.enabled());
        QCOMPARE(fake->requests, 2);
        QCOMPARE(spy.count(), 2);
    }

    void aRequestForWhatIsAlreadyTheCaseAsksNothing()
    {
        auto windows = std::make_unique<FakeWindows>(StartupTaskState::Disabled);
        const FakeWindows *fake = windows.get();
        StartupStore store(std::move(windows));
        QCOMPARE(store.setEnabled(false), QString());
        QCOMPARE(fake->requests, 0);
    }

    void whatTheWindowsSettingsOrThePolicyDecideIsNotChangedAndIsSaid_data()
    {
        QTest::addColumn<int>("code");
        QTest::addColumn<bool>("enabledShown");
        QTest::newRow("turned off by the person") << 1 << false;
        QTest::newRow("forbidden by policy") << 3 << false;
        QTest::newRow("forced by policy") << 4 << true;
    }

    void whatTheWindowsSettingsOrThePolicyDecideIsNotChangedAndIsSaid()
    {
        QFETCH(const int, code);
        QFETCH(const bool, enabledShown);
        auto windows = std::make_unique<FakeWindows>(startupTaskStateFromCode(code));
        const FakeWindows *fake = windows.get();
        StartupStore store(std::move(windows));
        QVERIFY(store.locked());
        QVERIFY(!store.reason().isEmpty());
        QCOMPARE(store.enabled(), enabledShown);
        QVERIFY(!store.setEnabled(!enabledShown).isEmpty()); // said, not done
        QCOMPARE(fake->requests, 0);                         // and Windows was not even asked
        QCOMPARE(store.enabled(), enabledShown);
    }

    void aRefusalOfWindowsIsReportedAndTheStateShownIsStillWindows()
    {
        auto windows = std::make_unique<FakeWindows>(StartupTaskState::Disabled);
        windows->obeys = false; // Windows answers, but leaves the task off
        StartupStore store(std::move(windows));
        QVERIFY(!store.setEnabled(true).isEmpty());
        QVERIFY(!store.enabled());
    }

    void aStateThatWindowsDoesNotGiveIsNotGuessed()
    {
        StartupStore store(std::make_unique<FakeWindows>(std::nullopt));
        QVERIFY(store.available());
        QVERIFY(!store.enabled());
        QVERIFY(store.locked());
        QVERIFY(!store.setEnabled(true).isEmpty());
    }

    void whenWindowsDoesNotAnswerTheCodeItGaveIsShownSoTheFailureCanBeTold()
    {
        auto windows = std::make_unique<FakeWindows>(std::nullopt);
        windows->why = QStringLiteral("0x80070490 Element not found.");
        const StartupStore store(std::move(windows));
        QVERIFY(store.reason().contains(QStringLiteral("0x80070490 Element not found.")));
        const StartupStore silent(std::make_unique<FakeWindows>(std::nullopt)); // no code to give: the sentence alone
        QVERIFY(!silent.reason().contains(QLatin1Char('(')));
    }
};

QTEST_GUILESS_MAIN(TestStartupStore)
#include "test_startupstore.moc"
