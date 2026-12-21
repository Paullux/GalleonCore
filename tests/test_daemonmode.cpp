// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

// "Keyboard only" as a setting: the file is untrusted input (bounded, exactly its keys, a boolean, or nothing), a missing one means off, and the
// decision of galleond is pure: the option wins, the saved choice never turns a one-shot tool of the module into an error.
#include "DaemonMode.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using namespace galleond;

namespace {

bool writeRaw(const QString &path, const QByteArray &bytes)
{
    QFile file(path);
    return file.open(QIODevice::WriteOnly | QIODevice::Truncate) && file.write(bytes) == bytes.size();
}

} // namespace

class TestDaemonMode : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void theChoiceIsReadBackAsItWasWritten()
    {
        const QTemporaryDir dir;
        const QString path = dir.filePath("keyboard-only.json");
        QVERIFY(writeKeyboardOnly(path, true));
        QCOMPARE(readKeyboardOnly(path), std::optional<bool>(true));
        QVERIFY(writeKeyboardOnly(path, false));
        QCOMPARE(readKeyboardOnly(path), std::optional<bool>(false));
    }

    void aMissingFileSaysNothing()
    {
        const QTemporaryDir dir;
        QString why;
        QVERIFY(!readKeyboardOnly(dir.filePath("none.json"), &why));
        QVERIFY(!why.isEmpty());
    }

    void aDamagedFileOnDiskSaysNothing()
    {
        const QTemporaryDir dir;
        const QString path = dir.filePath("keyboard-only.json");
        QVERIFY(writeRaw(path, QByteArray(MaxDaemonModeBytes * 4, 'x')));
        QString why;
        QVERIFY(!readKeyboardOnly(path, &why));
        QVERIFY(!why.isEmpty());
    }

    void aFileOutOfShapeIsRefusedWithAReason()
    {
        const QList<QByteArray> bad = {
            {},                                                                  // empty
            "not json",                                                          // not JSON
            "[true]",                                                            // not an object
            R"({"version":1})",                                                  // a key missing
            R"({"version":1,"keyboardOnly":true,"extra":1})",                    // a key too many
            R"({"version":2,"keyboardOnly":true})",                              // another version
            R"({"version":1,"keyboardOnly":"yes"})",                             // not a boolean
            R"({"version":1,"keyboardOnly":1})",                                 // a number is not a boolean
            QByteArray(R"({"version":1,"keyboardOnly":true,"pad":")") + QByteArray(400, 'x') + "\"}", // too large
        };
        for (const QByteArray &bytes : bad) {
            QString why;
            QVERIFY2(!parseKeyboardOnly(bytes, &why), bytes.left(40).constData());
            QVERIFY(!why.isEmpty());
        }
    }

    void theOptionAlwaysWins()
    {
        QVERIFY(keyboardOnlyChosen(true, false, std::nullopt));
        QVERIFY(keyboardOnlyChosen(true, false, false));
        QVERIFY(keyboardOnlyChosen(true, true, false));
    }

    void theSavedChoiceAppliesWhenNoOptionIsGiven()
    {
        QVERIFY(keyboardOnlyChosen(false, false, true));
        QVERIFY(!keyboardOnlyChosen(false, false, false));
        QVERIFY(!keyboardOnlyChosen(false, false, std::nullopt)); // no file: off, as before the setting existed
    }

    void theSavedChoiceDoesNotTurnAToolOfTheModuleIntoAnError()
    {
        QVERIFY(!keyboardOnlyChosen(false, true, true));
    }

    void theFileIsWrittenOnlyWithItsOwnKeys()
    {
        QCOMPARE(parseKeyboardOnly(encodeKeyboardOnly(true)), std::optional<bool>(true));
        const QByteArray text = encodeKeyboardOnly(false);
        QVERIFY(text.size() < MaxDaemonModeBytes);
    }
};

QTEST_APPLESS_MAIN(TestDaemonMode)
#include "test_daemonmode.moc"
