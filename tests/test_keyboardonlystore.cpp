// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

// The choice "keyboard only" as Bosun holds it: off unless chosen, written at each change to the file galleond reads, and it never reaches a device.
#include "KeyboardOnlyStore.h"

#include <DaemonMode.h>

#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace bosun;

class TestKeyboardOnlyStore : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void withoutAFileTheModuleIsUsed()
    {
        const QTemporaryDir dir;
        const KeyboardOnlyStore store(dir.filePath("keyboard-only.json"));
        QVERIFY(!store.keyboardOnly());
    }

    void aDamagedFileMeansTheModuleIsUsed()
    {
        const QTemporaryDir dir;
        QFile file(dir.filePath("keyboard-only.json"));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(R"({"version":1,"keyboardOnly":"yes"})");
        file.close();
        const KeyboardOnlyStore store(dir.filePath("keyboard-only.json"));
        QVERIFY(!store.keyboardOnly());
    }

    void aChoiceIsWrittenAtOnceAndReadBackByANewStoreAndByGalleond()
    {
        const QTemporaryDir dir;
        const QString path = dir.filePath("keyboard-only.json");
        {
            KeyboardOnlyStore store(path);
            const QSignalSpy changed(&store, &KeyboardOnlyStore::changed);
            QVERIFY(store.setKeyboardOnly(true).isEmpty());
            QCOMPARE(changed.count(), 1);
        }
        QCOMPARE(galleond::readKeyboardOnly(path).value_or(false), true); // what galleond reads
        const KeyboardOnlyStore again(path);
        QVERIFY(again.keyboardOnly());
    }

    void choosingTheSameThingWritesNothingAndSaysNothing()
    {
        const QTemporaryDir dir;
        const QString path = dir.filePath("keyboard-only.json");
        KeyboardOnlyStore store(path);
        const QSignalSpy changed(&store, &KeyboardOnlyStore::changed);
        QVERIFY(store.setKeyboardOnly(false).isEmpty());
        QCOMPARE(changed.count(), 0);
        QVERIFY(!QFile::exists(path));
    }

    void withoutAPathNothingIsWritten()
    {
        KeyboardOnlyStore store;
        QVERIFY(store.setKeyboardOnly(true).isEmpty());
        QVERIFY(store.keyboardOnly());
    }

    void aFileThatCannotBeWrittenIsSaidAndTheChoiceIsKeptInMemory()
    {
        const QTemporaryDir dir;
        KeyboardOnlyStore store(dir.filePath("no-such-folder/inside/a/file/that/is/a/file.json/")); // a path that cannot be a file
        QVERIFY(!store.setKeyboardOnly(true).isEmpty());
        QVERIFY(store.keyboardOnly());
    }
};

QTEST_MAIN(TestKeyboardOnlyStore)
#include "test_keyboardonlystore.moc"
