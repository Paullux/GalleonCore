// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later
#include "GuideLinks.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSignalSpy>
#include <QTest>

class TestGuideLinks : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void everyTopicLeadsToAPageOfTheGuideInTheSameLanguage()
    {
        QCOMPARE(bosun::GuideLinks::url("keyboard", "fr").toString(),
                 QStringLiteral("https://galleoncore.xyz/guide/lighting/keyboard.html?lang=fr"));
        QCOMPARE(bosun::GuideLinks::url("dials", "de").toString(),
                 QStringLiteral("https://galleoncore.xyz/guide/screens/dials.html?lang=de"));
    }
    void anUnknownTopicLeadsToTheHomePageAndAnUnknownLanguageToEnglish()
    {
        QCOMPARE(bosun::GuideLinks::url("../../evil", "fr").toString(), QStringLiteral("https://galleoncore.xyz/guide?lang=fr"));
        QCOMPARE(bosun::GuideLinks::url("keyboard", "xx&evil=1").toString(),
                 QStringLiteral("https://galleoncore.xyz/guide/lighting/keyboard.html?lang=en"));
    }
    void openAsksTheApplicationToOpenTheUrl()
    {
        bosun::GuideLinks links;
        QSignalSpy spy(&links, &bosun::GuideLinks::openUrlRequested);
        links.open("widgets", "es");
        QCOMPARE(spy.count(), 1);
        QCOMPARE(spy.first().first().toUrl().host(), QStringLiteral("galleoncore.xyz"));
    }
    void everyTopicNamesAPageAndAnAnchorOfTheGeneratedGuide()
    {
        QFile config(QStringLiteral(GALLEON_SOURCE_GUIDE_CONFIG));
        QVERIFY(config.open(QIODevice::ReadOnly));
        const auto parcours = QJsonDocument::fromJson(config.readAll()).object().value("parcours").toArray();
        QSet<QString> pages;
        for (const auto &p : parcours)
            for (const auto &page : p.toObject().value("pages").toArray())
                pages.insert(p.toObject().value("id").toString() + "/" + (page.isObject() ? page.toObject().value("id").toString() : page.toString()));
        QVERIFY(!pages.isEmpty());
        int count = 0;
        const auto *topics = bosun::GuideLinks::topics(count);
        for (int i = 0; i < count; ++i) {
            QVERIFY2(pages.contains(QString::fromLatin1(topics[i].page)), topics[i].name);
            const QString path = QStringLiteral(GALLEON_SOURCE_SITE) + "/guide/" + topics[i].page + ".html";
            QFile file(path);
            QVERIFY2(file.open(QIODevice::ReadOnly), qPrintable(path));
            if (*topics[i].anchor) QVERIFY2(file.readAll().contains(QByteArray("id=\"") + topics[i].anchor + "\""), topics[i].name);
        }
    }
};

QTEST_GUILESS_MAIN(TestGuideLinks)
#include "test_guidelinks.moc"
