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
        QVERIFY(none.right == RightDialMode::Seek); // the right dial scrolls the media, as it always did
        QVERIFY(!none.brightnessActive());
    }

    void aFileWrittenByTheCodeIsReadBackTheSame()
    {
        const QTemporaryDir dir;
        const QString path = dir.filePath("dial-actions.json");
        const DialActionSettings chosen{.volume = false, .right = RightDialMode::Brightness, .monitor = true, .module = false, .rgb = true};
        QVERIFY(writeDialActionSettings(path, chosen));
        QCOMPARE(readDialActionSettings(path).value_or(DialActionSettings{}), chosen);
        QVERIFY(writeDialActionSettings(path, {}));
        QCOMPARE(readDialActionSettings(path).value_or(chosen), DialActionSettings{});
    }

    void theRightDialIsABrightnessDialOnlyInTheBrightnessModeWhateverIsTicked()
    {
        QVERIFY(!(DialActionSettings{.volume = true, .right = RightDialMode::Seek, .monitor = true, .module = true, .rgb = true}).brightnessActive());
        QVERIFY((DialActionSettings{.volume = true, .right = RightDialMode::Brightness}).brightnessActive()); // with nothing ticked it then does nothing
    }

    void aFileOfVersionOneMeansWhatItMeantBeforeTheRightDialHadAMode()
    {
        const auto none = parseDialActionSettings(R"({"version":1,"volume":true,"monitor":false,"module":false,"rgb":false})");
        QVERIFY(none.has_value());
        QVERIFY(none.value_or(DialActionSettings{.right = RightDialMode::Brightness}).right == RightDialMode::Seek);
        const auto ticked = parseDialActionSettings(R"({"version":1,"volume":false,"monitor":false,"module":true,"rgb":false})");
        QVERIFY(ticked.has_value());
        QVERIFY(ticked.value_or(DialActionSettings{}).right == RightDialMode::Brightness); // a ticked target meant the brightness
        QVERIFY(!ticked.value_or(DialActionSettings{}).volume);
        // A version 1 file with the key of version 2, or the reverse, is not exactly its version.
        QVERIFY(!parseDialActionSettings(R"({"version":1,"volume":true,"right":"seek","monitor":false,"module":false,"rgb":false})").has_value());
        QVERIFY(!parseDialActionSettings(R"({"version":2,"volume":true,"monitor":false,"module":false,"rgb":false})").has_value());
    }

    void aFileThatIsNotExactlyRightIsRefusedWithAReason()
    {
        const QList<QByteArray> bad = {
            {},
            "not json",
            "[]",
            R"({"version":2,"volume":true,"right":"seek","monitor":false,"module":false})",                          // a key missing
            R"({"version":2,"volume":true,"right":"seek","monitor":false,"module":false,"rgb":false,"extra":1})",    // a key too many
            R"({"version":3,"volume":true,"right":"seek","monitor":false,"module":false,"rgb":false})",              // an unknown version
            R"({"version":"2","volume":true,"right":"seek","monitor":false,"module":false,"rgb":false})",            // a string is not a number
            R"({"volume":true,"right":"seek","monitor":false,"module":false,"rgb":false})",                          // no version
            R"({"version":2,"volume":1,"right":"seek","monitor":false,"module":false,"rgb":false})",                 // a number is not a boolean
            R"({"version":2,"volume":true,"right":"seek","monitor":"false","module":false,"rgb":false})",            // a string is not a boolean
            R"({"version":2,"volume":true,"right":"seek","monitor":false,"module":null,"rgb":false})",               // null is not a boolean
            R"({"version":2,"volume":true,"right":"both","monitor":false,"module":false,"rgb":false})",              // not one of the two modes
            R"({"version":2,"volume":true,"right":true,"monitor":false,"module":false,"rgb":false})",                // a boolean is not a mode
            R"({"version":2,"volume":true,"right":"Seek","monitor":false,"module":false,"rgb":false})",              // the names are exact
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

    void theVolumeOfTheLeftDialAndTheSeekOfTheRightDialEachFollowTheirChoice()
    {
        const DialActionSettings volumeAndSeek{.volume = true, .right = RightDialMode::Seek};
        const DialActionSettings noVolumeAndBrightness{.volume = false, .right = RightDialMode::Brightness};
        QVERIFY(dialTurnIsAllowed(volumeAndSeek, 0, TurnKind::Volume));
        QVERIFY(dialTurnIsAllowed(volumeAndSeek, 1, TurnKind::Seek));
        QVERIFY(!dialTurnIsAllowed(noVolumeAndBrightness, 0, TurnKind::Volume)); // the volume of the left dial is taken away
        QVERIFY(!dialTurnIsAllowed(noVolumeAndBrightness, 1, TurnKind::Seek));   // and the seek of the right dial, in the brightness mode
        // The two choices do not touch each other, nor the other turns.
        QVERIFY(dialTurnIsAllowed({.volume = true, .right = RightDialMode::Brightness}, 0, TurnKind::Volume));
        QVERIFY(dialTurnIsAllowed({.volume = false, .right = RightDialMode::Seek}, 1, TurnKind::Seek));
        QVERIFY(dialTurnIsAllowed(noVolumeAndBrightness, 0, TurnKind::Seek));    // a seek on the left dial is not decided by this file
        QVERIFY(dialTurnIsAllowed(noVolumeAndBrightness, 1, TurnKind::Volume));  // nor a volume on the right dial
        QVERIFY(dialTurnIsAllowed(noVolumeAndBrightness, 0, TurnKind::Other));
        QVERIFY(dialTurnIsAllowed(noVolumeAndBrightness, 1, TurnKind::Other));
    }

    void theFileHoldsOnlyTheChoicesAndNoLevelNorKey()
    {
        const QByteArray text = encodeDialActionSettings({.volume = true, .right = RightDialMode::Brightness, .monitor = true, .module = true, .rgb = true});
        QCOMPARE(text.count(':'), 6); // version, the mode of the right dial and the four choices, nothing else
    }
};

QTEST_GUILESS_MAIN(TestDialActionSettings)
#include "test_dialactionsettings.moc"
