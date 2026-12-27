// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

// The language of the words galleond writes itself on the module's screen: what decides is pure (the preference of Bosun, the languages of the system, the
// names), and the file that carries the preference is read, never written, and never trusted.
#include "InterfaceLanguage.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using namespace galleond;

namespace {

bool writeFile(const QString &path, const QByteArray &bytes)
{
    QFile file(path);
    return file.open(QIODevice::WriteOnly | QIODevice::Truncate) && file.write(bytes) == bytes.size();
}

} // namespace

class TestInterfaceLanguage : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void aChosenLanguageWinsOverTheSystemOne()
    {
        QCOMPARE(interfaceLanguage(QStringLiteral("de"), {QStringLiteral("fr-FR")}), QStringLiteral("de"));
        QCOMPARE(interfaceLanguage(QStringLiteral("es"), {}), QStringLiteral("es"));
    }

    void theSystemLanguageIsUsedForSystemOrAnythingThatIsNotOneOfTheFour()
    {
        const QStringList system = {QStringLiteral("it-IT"), QStringLiteral("fr_CA"), QStringLiteral("en-US")}; // the first shipped one counts
        QCOMPARE(interfaceLanguage(QStringLiteral("system"), system), QStringLiteral("fr"));
        QCOMPARE(interfaceLanguage({}, system), QStringLiteral("fr"));
        QCOMPARE(interfaceLanguage(QStringLiteral("it"), system), QStringLiteral("fr")); // not shipped: not trusted
        QCOMPARE(interfaceLanguage(QStringLiteral("../../etc"), system), QStringLiteral("fr"));
        QCOMPARE(interfaceLanguage(QStringLiteral("DE-AT"), {}), QStringLiteral("en")); // only the exact codes
        QCOMPARE(interfaceLanguage(QStringLiteral("system"), {QStringLiteral("DE-at")}), QStringLiteral("de")); // the system's names are read leniently
    }

    void noShippedLanguageGivesEnglish()
    {
        QCOMPARE(interfaceLanguage(QStringLiteral("system"), {QStringLiteral("ja-JP"), QStringLiteral("zh")}), QStringLiteral("en"));
        QCOMPARE(interfaceLanguage({}, {}), QStringLiteral("en"));
    }

    void theLevelsAreNamedInEachLanguageAndEnglishIsTheFallback()
    {
        QCOMPARE(levelLabel(LevelKind::Brightness, QStringLiteral("fr")), QStringLiteral("Luminosité"));
        QCOMPARE(levelLabel(LevelKind::Brightness, QStringLiteral("de")), QStringLiteral("Helligkeit"));
        QCOMPARE(levelLabel(LevelKind::Brightness, QStringLiteral("es")), QStringLiteral("Brillo"));
        QCOMPARE(levelLabel(LevelKind::Brightness, QStringLiteral("en")), QStringLiteral("Brightness"));
        QCOMPARE(levelLabel(LevelKind::Volume, QStringLiteral("fr")), QStringLiteral("Volume"));
        QCOMPARE(levelLabel(LevelKind::Volume, QStringLiteral("de")), QStringLiteral("Lautstärke"));
        QCOMPARE(levelLabel(LevelKind::Volume, QStringLiteral("es")), QStringLiteral("Volumen"));
        QCOMPARE(levelLabel(LevelKind::Volume, QStringLiteral("en")), QStringLiteral("Volume"));
        QCOMPARE(levelLabel(LevelKind::Brightness, QStringLiteral("xx")), QStringLiteral("Brightness"));
        QCOMPARE(levelLabel(LevelKind::Volume, {}), QStringLiteral("Volume"));
    }

    void theLanguageIsFoundInTheInterfaceSectionOnlyAsTheWriterOfBosunWritesIt()
    {
        QCOMPARE(preferenceInText(QStringLiteral("[interface]\nlanguage=fr\n")), QStringLiteral("fr"));
        QCOMPARE(preferenceInText(QStringLiteral("[other]\nx=1\n[interface]\r\nlanguage = de \r\n")), QStringLiteral("de")); // other sections, spaces and CRLF
        QCOMPARE(preferenceInText(QStringLiteral("[interface]\nlanguage=\"es\"\n")), QStringLiteral("es"));
        QCOMPARE(preferenceInText(QStringLiteral("[other]\nlanguage=fr\n")), QString()); // the same key in another section is not it
        QCOMPARE(preferenceInText(QStringLiteral("language=fr\n")), QString());           // nor a key outside any section
        QCOMPARE(preferenceInText(QStringLiteral("[interface]\nlanguage_x=fr\n")), QString());
        QCOMPARE(preferenceInText({}), QString());
    }

    void theSavedPreferenceIsReadAndAMissingOrTooLargeFileSaysNothing()
    {
        const QTemporaryDir dir;
        const QString file = dir.filePath("bosun.conf");
        QCOMPARE(readInterfacePreference(file), QString()); // no file
        QVERIFY(writeFile(file, "[interface]\nlanguage=fr\n"));
        QCOMPARE(readInterfacePreference(file), QStringLiteral("fr"));
        QVERIFY(writeFile(file, "[interface]\nlanguage=system\n"));
        QCOMPARE(readInterfacePreference(file), QStringLiteral("system"));
        QVERIFY(writeFile(file, "[other]\nkey=1\n"));
        QCOMPARE(readInterfacePreference(file), QString());
        QVERIFY(writeFile(file, "[interface]\nlanguage=fr\n" + QByteArray(MaxInterfaceSettingsBytes + 1, '#')));
        QCOMPARE(readInterfacePreference(file), QString()); // too large: not read
    }

    void theSourceFollowsAChangeOfTheFileAndNeverWritesIt()
    {
        const QTemporaryDir dir;
        const QString file = dir.filePath("bosun.conf");
        InterfaceLanguageSource source(file, [] { return QStringList{QStringLiteral("es-ES")}; });
        QCOMPARE(source.language(), QStringLiteral("es")); // no file: the system
        QVERIFY(writeFile(file, "[interface]\nlanguage=fr\n"));
        QCOMPARE(source.language(), QStringLiteral("fr")); // Bosun saved a choice: followed without restarting
        QVERIFY(writeFile(file, "[interface]\nlanguage=de\n"));
        QFile::setPermissions(file, QFile::permissions(file)); // (the size is the same: the date is what moves)
        QTRY_COMPARE_WITH_TIMEOUT(source.language(), QStringLiteral("de"), 3000);
        QVERIFY(writeFile(file, "[interface]\nlanguage=klingon\n")); // not one of the four: the system's
        QTRY_COMPARE_WITH_TIMEOUT(source.language(), QStringLiteral("es"), 3000);
        QVERIFY(QFile::remove(file));
        QCOMPARE(source.language(), QStringLiteral("es"));
        QVERIFY(!QFile::exists(file)); // reading never creates it
    }
};

QTEST_GUILESS_MAIN(TestInterfaceLanguage)
#include "test_interfacelanguage.moc"
