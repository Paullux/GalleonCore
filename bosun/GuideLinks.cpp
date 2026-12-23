// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later
#include "GuideLinks.h"

#include <array>

namespace bosun {
namespace {
constexpr std::array<GuideLinks::Topic, 12> kTopics{{
    {"theme", "customize/theme-tabs", ""},
    {"newtab", "customize/create-theme", ""},
    {"keyeditor", "customize/key-actions", ""},
    {"wallpapers", "customize/wallpapers", ""},
    {"keyboard", "lighting/keyboard", ""},
    {"widgets", "screens/widgets", ""},
    {"screensavers", "screens/screensavers", ""},
    {"dials", "screens/dials", ""},
    {"gaming", "gaming/gaming", ""},
    {"gamemode", "gaming/game-mode", ""},
    {"updates", "start/updates", ""},
    {"problem", "troubleshooting/report-problem", ""},
}};
// The site's pages Bosun links to, by the name the window uses; "home" is the front page. Each is a file of site/
// (home: index.html), checked by tests/test_guidelinks.cpp.
constexpr std::array<const char *, 3> kSitePages{"home", "themes", "keys-fx"};
bool known(const QString &language)
{
    return language == QLatin1String("en") || language == QLatin1String("fr") || language == QLatin1String("de") || language == QLatin1String("es");
}
} // namespace

std::span<const GuideLinks::Topic> GuideLinks::topics()
{
    return kTopics;
}

QUrl GuideLinks::url(const QString &topic, const QString &language)
{
    // The pages hold the four languages: the language is chosen by the "#<section>-<lang>" anchor of the
    // hub or by the language saved on the site; the page itself is the same, so the language travels in
    // the anchor only when the topic has one. Without one, the site's own saved language applies.
    const QString lang = known(language) ? language : QStringLiteral("en");
    const QString base = QStringLiteral("https://galleoncore.xyz/guide");
    for (const auto &t : kTopics) {
        if (topic != QLatin1String(t.name)) continue;
        QUrl result(base + QLatin1Char('/') + QLatin1String(t.page) + QStringLiteral(".html"));
        const QString anchor = QLatin1String(t.anchor);
        result.setQuery(QStringLiteral("lang=") + lang);
        if (!anchor.isEmpty()) result.setFragment(anchor);
        return result;
    }
    QUrl home(base);
    home.setQuery(QStringLiteral("lang=") + lang);
    return home;
}

std::span<const char *const> GuideLinks::sitePages()
{
    return kSitePages;
}

QUrl GuideLinks::siteUrl(const QString &page, const QString &language)
{
    const QString lang = known(language) ? language : QStringLiteral("en");
    QString path = QStringLiteral("https://galleoncore.xyz/");
    for (const char *name : kSitePages) {
        if (page == QLatin1String(name) && page != QLatin1String("home")) path += page; // the site's addresses have no .html
    }
    QUrl result(path);
    result.setQuery(QStringLiteral("lang=") + lang);
    return result;
}

void GuideLinks::openSite(const QString &page, const QString &language)
{
    Q_EMIT openUrlRequested(siteUrl(page, language));
}

void GuideLinks::open(const QString &topic, const QString &language)
{
    Q_EMIT openUrlRequested(url(topic, language));
}

} // namespace bosun
