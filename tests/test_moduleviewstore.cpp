// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

// Bosun's side of module-view.json: it knows what the module shows only while galleond's word is current and well formed, and says nothing more than that.

#include "ModuleViewStore.h"

#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace galleond;
using bosun::ModuleViewStore;

namespace {

ModuleView view(const QString &page, qint64 time, const QString &mode = QStringLiteral("pages"))
{
    return {.page = page, .theme = QStringLiteral("system"), .mode = mode, .time = time};
}

} // namespace

class TestModuleViewStore : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void aCurrentStateIsKnownAndFollowsEachChangeOfPage()
    {
        const QTemporaryDir dir;
        const QString path = dir.filePath("module-view.json");
        qint64 clock = 1000;
        const ModuleViewStore store(path, [&] { return clock; });
        QVERIFY(!store.known());
        const QSignalSpy changed(&store, &ModuleViewStore::changed);
        QVERIFY(writeModuleView(path, view(QStringLiteral("system"), 1000)));
        QTRY_VERIFY_WITH_TIMEOUT(store.known(), 3000);
        QCOMPARE(store.page(), QStringLiteral("system"));
        QCOMPARE(store.theme(), QStringLiteral("system"));
        QCOMPARE(store.mode(), QStringLiteral("pages"));
        QVERIFY(writeModuleView(path, view(QStringLiteral("games"), 1001, QStringLiteral("gaming"))));
        QTRY_COMPARE_WITH_TIMEOUT(store.page(), QStringLiteral("games"), 3000);
        QCOMPARE(store.mode(), QStringLiteral("gaming"));
        QVERIFY(changed.size() >= 2);
    }

    void aHeartbeatThatChangesNothingIsNotAChange()
    {
        const QTemporaryDir dir;
        const QString path = dir.filePath("module-view.json");
        qint64 clock = 1000;
        QVERIFY(writeModuleView(path, view(QStringLiteral("system"), 1000)));
        ModuleViewStore store(path, [&] { return clock; });
        QVERIFY(store.known());
        const QSignalSpy changed(&store, &ModuleViewStore::changed);
        clock = 1015;
        QVERIFY(writeModuleView(path, view(QStringLiteral("system"), 1015)));
        store.refresh();
        QCOMPARE(changed.size(), 0);
        QVERIFY(store.known());
    }

    void aStateThatGrewOldIsNotWhatTheModuleShowsNow()
    {
        const QTemporaryDir dir;
        const QString path = dir.filePath("module-view.json");
        qint64 clock = 1000;
        QVERIFY(writeModuleView(path, view(QStringLiteral("system"), 1000)));
        ModuleViewStore store(path, [&] { return clock; });
        QVERIFY(store.known());
        const QSignalSpy changed(&store, &ModuleViewStore::changed);
        clock = 1000 + ModuleViewMaxAgeSeconds + 1; // galleond stopped writing
        store.refresh();
        QVERIFY(!store.known());
        QVERIFY(store.page().isEmpty());
        QCOMPARE(changed.size(), 1);
    }

    void aFileThatIsNotAViewIsNotKnown()
    {
        const QTemporaryDir dir;
        const QString path = dir.filePath("module-view.json");
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        QVERIFY(file.write("{\"version\":1,\"page\":\"x\",\"mode\":\"pages\"}") > 0); // a field missing
        file.close();
        const ModuleViewStore store(path, [] { return qint64(1); });
        QVERIFY(!store.known());
    }

    void withoutAFileNothingIsKnownAndNoFolderIsWatched()
    {
        const ModuleViewStore store;
        QVERIFY(!store.known());
        QVERIFY(store.mode().isEmpty());
    }
};

QTEST_MAIN(TestModuleViewStore)
#include "test_moduleviewstore.moc"
