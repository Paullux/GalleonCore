// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

// What the dials do when turned without a press: the file is read as untrusted input.
#include "DialActionSettings.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using namespace galleond;

class TestDialActionSettings : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void withoutAFileTheDialsDoWhatTheyDidBefore()
    {
        const DialActionSettings none;
        QVERIFY(none.volume);
        QVERIFY(!none.brightnessActive());
    }

    void aFileWrittenByTheCodeIsReadBackTheSame()
    {
        const QTemporaryDir dir;
        const QString path = dir.filePath("dial-actions.json");
        const DialActionSettings chosen{.volume = false, .monitor = true, .module = false, .rgb = true};
        QVERIFY(writeDialActionSettings(path, chosen));
        QCOMPARE(readDialActionSettings(path).value_or(DialActionSettings{}), chosen);
        QVERIFY(writeDialActionSettings(path, {}));
        QCOMPARE(readDialActionSettings(path).value_or(chosen), DialActionSettings{});
    }

    void theRightDialIsABrightnessDialOnlyWhenATargetIsTicked()
    {
        QVERIFY(!(DialActionSettings{.volume = true, .monitor = false, .module = false, .rgb = false}).brightnessActive());
        QVERIFY((DialActionSettings{.volume = false, .monitor = true, .module = false, .rgb = false}).brightnessActive());
        QVERIFY((DialActionSettings{.volume = false, .monitor = false, .module = true, .rgb = false}).brightnessActive());
        QVERIFY((DialActionSettings{.volume = false, .monitor = false, .module = false, .rgb = true}).brightnessActive());
    }

    void aFileThatIsNotExactlyRightIsRefusedWithAReason()
    {
        const QList<QByteArray> bad = {
            {},
            "not json",
            "[]",
            R"({"version":1,"volume":true,"monitor":false,"module":false})",                          // a key missing
            R"({"version":1,"volume":true,"monitor":false,"module":false,"rgb":false,"extra":1})",    // a key too many
            R"({"version":2,"volume":true,"monitor":false,"module":false,"rgb":false})",              // an unknown version
            R"({"version":"1","volume":true,"monitor":false,"module":false,"rgb":false})",            // a string is not a number
            R"({"volume":true,"monitor":false,"module":false,"rgb":false})",                          // no version
            R"({"version":1,"volume":1,"monitor":false,"module":false,"rgb":false})",                 // a number is not a boolean
            R"({"version":1,"volume":true,"monitor":"false","module":false,"rgb":false})",            // a string is not a boolean
            R"({"version":1,"volume":true,"monitor":false,"module":null,"rgb":false})",               // null is not a boolean
        };
        for (const QByteArray &file : bad) {
            QString why;
            QVERIFY2(!parseDialActionSettings(file, &why).has_value(), file.constData());
            QVERIFY(!why.isEmpty());
        }
    }

    void aFileThatIsTooLargeIsRefusedWhateverItHolds()
    {
        QByteArray big = encodeDialActionSettings({});
        big.append(QByteArray(MaxDialActionSettingsBytes, ' '));
        QVERIFY(!parseDialActionSettings(big).has_value());
    }

    void aMissingOrUnreadableFileGivesNothing()
    {
        const QTemporaryDir dir;
        QString why;
        QVERIFY(!readDialActionSettings(dir.filePath("absent.json"), &why).has_value());
        QVERIFY(!why.isEmpty());
        QVERIFY(!readDialActionSettings(dir.path()).has_value()); // a folder is not a file of settings
    }

    void onlyTheLeftDialLosesItsVolumeWhenTheVolumeIsNotChosen()
    {
        const DialActionSettings chosen{.volume = true};
        const DialActionSettings notChosen{.volume = false};
        QVERIFY(dialTurnIsAllowed(chosen, 0, true));
        QVERIFY(!dialTurnIsAllowed(notChosen, 0, true));      // the volume of the left dial is the only thing that is taken away
        QVERIFY(dialTurnIsAllowed(notChosen, 0, false));      // the same dial, another action (a seek)
        QVERIFY(dialTurnIsAllowed(notChosen, 1, true));       // the right dial, even if it were set to a volume
        QVERIFY(dialTurnIsAllowed(notChosen, 1, false));
    }

    void theFileHoldsOnlyTheChoicesAndNoLevelNorKey()
    {
        const QByteArray text = encodeDialActionSettings({.volume = true, .monitor = true, .module = true, .rgb = true});
        QCOMPARE(text.count(':'), 5); // version and the four choices, nothing else
    }
};

QTEST_GUILESS_MAIN(TestDialActionSettings)
#include "test_dialactionsettings.moc"
