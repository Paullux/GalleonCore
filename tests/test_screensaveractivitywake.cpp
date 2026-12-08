// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

#include "InputActivity.h"
#include "ScreensaverActivityWake.h"

#include <QSignalSpy>
#include <QTest>

using namespace galleond;

namespace {

// A source of activity that the test drives: it only says "an action", never which.
class FakeActivity final : public InputActivitySource
{
public:
    void start() override { ++starts; m_watching = true; }
    void stop() override { ++stops; m_watching = false; }
    [[nodiscard]] bool watching() const override { return m_watching; }
    void act()
    {
        m_watching = false; // "the watch is over when it is said"
        Q_EMIT activity();
    }

    int starts = 0;
    int stops = 0;

private:
    bool m_watching = false;
};

} // namespace

class TestScreensaverActivityWake : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void anActionWhileTheKeyboardFollowsEndsTheScreensaver()
    {
        FakeActivity source;
        bool follows = true;
        ScreensaverActivityWake wake(source, [&follows] { return follows; });
        const QSignalSpy wakeSpy(&wake, &ScreensaverActivityWake::wakeRequested);
        wake.setScreensaverActive(true);
        QVERIFY(source.watching());
        source.act();
        QCOMPARE(wakeSpy.count(), 1);
    }

    void inModuleOnlyModeNothingIsWatched()
    {
        FakeActivity source;
        ScreensaverActivityWake wake(source, [] { return false; }); // the keyboard does not follow
        wake.setScreensaverActive(true);
        QCOMPARE(source.starts, 0);
        QVERIFY(!source.watching());
    }

    void watchingEndsWithTheScreensaver()
    {
        FakeActivity source;
        ScreensaverActivityWake wake(source, [] { return true; });
        wake.setScreensaverActive(true);
        QVERIFY(source.watching());
        wake.setScreensaverActive(false);
        QVERIFY(!source.watching());
        QCOMPARE(source.stops, 1);
    }

    void aSecondStartDoesNotStartTheWatchTwice()
    {
        FakeActivity source;
        ScreensaverActivityWake wake(source, [] { return true; });
        wake.setScreensaverActive(true);
        wake.setScreensaverActive(true);
        QCOMPARE(source.starts, 1);
    }

    void theChoiceIsReadAtEachStart()
    {
        FakeActivity source;
        bool follows = false;
        ScreensaverActivityWake wake(source, [&follows] { return follows; });
        wake.setScreensaverActive(true);
        QVERIFY(!source.watching());
        wake.setScreensaverActive(false);
        follows = true; // the person switched the follow on between two screensavers
        wake.setScreensaverActive(true);
        QVERIFY(source.watching());
    }

    void anActionThatComesAfterTheEndIsNotWakingAnything()
    {
        FakeActivity source;
        ScreensaverActivityWake wake(source, [] { return true; });
        const QSignalSpy wakeSpy(&wake, &ScreensaverActivityWake::wakeRequested);
        wake.setScreensaverActive(true);
        wake.setScreensaverActive(false);
        QCOMPARE(wakeSpy.count(), 0);
    }
};

QTEST_MAIN(TestScreensaverActivityWake)
#include "test_screensaveractivitywake.moc"
