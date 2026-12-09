// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

// module-view.json: what galleond tells Bosun the module shows (the file format, how strictly it is read, and when it is written). Nothing in it is about a key.

#include "ModuleViewPublisher.h"
#include "ModuleViewState.h"

#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QTest>

using namespace galleond;

namespace {

ModuleView view(const QString &page = QStringLiteral("numpad"), const QString &theme = QStringLiteral("numpad"), const QString &mode = QStringLiteral("pages"), qint64 time = 100)
{
    return {.page = page, .theme = theme, .mode = mode, .time = time};
}

QByteArray withField(const QString &name, const QJsonValue &value)
{
    QJsonObject object = QJsonDocument::fromJson(encodeModuleView(view())).object();
    object.insert(name, value);
    return QJsonDocument(object).toJson(QJsonDocument::Compact);
}

} // namespace

class TestModuleView : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void aViewWrittenIsReadBackAsItWas()
    {
        QCOMPARE(parseModuleView(encodeModuleView(view())), std::optional<ModuleView>(view()));
        const ModuleView none = view({}, {}, QStringLiteral("night"), 5);
        QCOMPARE(parseModuleView(encodeModuleView(none)), std::optional<ModuleView>(none));
    }

    void theFileSaysWhatIsShownAndNothingAboutKeysOrDials()
    {
        const QJsonObject object = QJsonDocument::fromJson(encodeModuleView(view())).object();
        QStringList keys = object.keys();
        keys.sort();
        QCOMPARE(keys, QStringList({"mode", "page", "theme", "time", "version"}));
    }

    void whatIsNotExactlyAViewIsNotOne_data()
    {
        QTest::addColumn<QByteArray>("bytes");
        QTest::newRow("empty") << QByteArray();
        QTest::newRow("not json") << QByteArray("hello");
        QTest::newRow("an array") << QByteArray("[1,2]");
        QTest::newRow("an extra field") << withField("key", 3);
        QTest::newRow("a wrong version") << withField("version", 2);
        QTest::newRow("a page that is not text") << withField("page", 3);
        QTest::newRow("an unknown mode") << withField("mode", "media");
        QTest::newRow("a mode that is not text") << withField("mode", 1);
        QTest::newRow("a negative time") << withField("time", -1);
        QTest::newRow("a time with a fraction") << withField("time", 1.5);
        QTest::newRow("a time in the year 4000") << withField("time", 64000000000.0);
        QTest::newRow("a control character in a name") << withField("page", QStringLiteral("a\nb"));
        QTest::newRow("a name that is too long") << withField("theme", QString(MaxModuleViewName + 1, QLatin1Char('x')));
        QTest::newRow("too big") << (encodeModuleView(view()) + QByteArray(MaxModuleViewBytes, ' '));
    }

    void whatIsNotExactlyAViewIsNotOne()
    {
        QFETCH(QByteArray, bytes); // NOLINT(misc-const-correctness): QFETCH declares it
        QVERIFY(!parseModuleView(bytes));
    }

    void aViewIsCurrentOnlyForAMinuteAndNotFromTheFuture()
    {
        QVERIFY(isCurrentModuleView(view({}, {}, QStringLiteral("pages"), 1000), 1000));
        QVERIFY(isCurrentModuleView(view({}, {}, QStringLiteral("pages"), 1000), 1000 + ModuleViewMaxAgeSeconds));
        QVERIFY(!isCurrentModuleView(view({}, {}, QStringLiteral("pages"), 1000), 1000 + ModuleViewMaxAgeSeconds + 1));
        QVERIFY(!isCurrentModuleView(view({}, {}, QStringLiteral("pages"), 1000), 900));
    }

    void thePublisherWritesTheFirstLookThenOnlyWhatChangesThenAHeartbeat()
    {
        const QTemporaryDir dir;
        const QString path = dir.filePath("module-view.json");
        ModuleView now = view();
        qint64 clock = 1000;
        int samples = 0;
        ModuleViewPublisher publisher([&] { ++samples; return now; }, path, [&] { return clock; });
        const auto timeWritten = [&] { return readModuleView(path).value_or(ModuleView{}).time; };
        const auto pageWritten = [&] { return readModuleView(path).value_or(ModuleView{}).page; };

        publisher.tick();
        QVERIFY(readModuleView(path));
        QCOMPARE(timeWritten(), 1000);

        clock = 1005; // nothing changed: nothing written
        publisher.tick();
        QCOMPARE(timeWritten(), 1000);

        now.page = QStringLiteral("system"); // a page change is written at once
        clock = 1006;
        publisher.tick();
        QCOMPARE(pageWritten(), QStringLiteral("system"));
        QCOMPARE(timeWritten(), 1006);

        clock = 1006 + ModuleViewPublisher::HeartbeatSeconds; // nothing changed, but it is written again before it grows old
        publisher.tick();
        QCOMPARE(timeWritten(), clock);
        QCOMPARE(samples, 4);
    }

    void aModeThatTheReaderWouldRefuseIsNeverWritten()
    {
        const QTemporaryDir dir;
        const QString path = dir.filePath("module-view.json");
        ModuleViewPublisher publisher([] { return view(QStringLiteral("a"), QStringLiteral("a"), QStringLiteral("whatever")); }, path, [] { return qint64(1); });
        publisher.tick();
        QVERIFY(!QFile::exists(path));
    }

    void aWriteThatFailsIsTriedAgainAtTheNextLook()
    {
        const QTemporaryDir dir;
        const QString path = dir.filePath("a-file");
        QFile blocker(path); // a file where the folder of the state should be
        QVERIFY(blocker.open(QIODevice::WriteOnly));
        blocker.close();
        const QString target = path + "/module-view.json";
        ModuleViewPublisher publisher([] { return view(); }, target, [] { return qint64(1); });
        publisher.tick(); // cannot write; nothing is remembered as written
        QVERIFY(QFile::remove(path));
        QVERIFY(QDir().mkpath(path));
        publisher.tick();
        QVERIFY(readModuleView(target));
    }
};

QTEST_GUILESS_MAIN(TestModuleView)
#include "test_moduleview.moc"
