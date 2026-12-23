// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <span>

#include <QObject>
#include <QString>
#include <QUrl>

namespace bosun {

// Where Bosun's help buttons lead: the matching page of the online guide (site/guide/, built by
// tools/website/build_guide.py). Pure: the topic and the language go in, a fixed https URL on the
// project's own site comes out. Nothing typed by the person or read from a file is ever placed in the
// URL, and an unknown topic or language gives the guide's home page / English, never an arbitrary URL.
// The page of every topic is checked against the generated site by tests/test_guidelinks.cpp.
class GuideLinks final : public QObject
{
    Q_OBJECT
public:
    struct Topic {
        const char *name;    // what the window asks for (a kind of tab, a dialog)
        const char *page;    // "<parcours>/<page>" below /guide/
        const char *anchor;  // language-neutral section id inside the page, or ""
    };
    explicit GuideLinks(QObject *parent = nullptr) : QObject(parent) {}
    [[nodiscard]] static QUrl url(const QString &topic, const QString &language);
    [[nodiscard]] static std::span<const Topic> topics();
    // A page of the project's site outside the guide (the home page, the themes, the keyboard effects), in the
    // language of Bosun: the site's language is that of the link for the guide, that of the visitor elsewhere.
    // `page` is one of sitePages(); anything else gives the home page.
    [[nodiscard]] static QUrl siteUrl(const QString &page, const QString &language);
    [[nodiscard]] static std::span<const char *const> sitePages();
    // The same URL, opened by the application (main connects openUrlRequested to QDesktopServices;
    // tests never open a browser).
    Q_INVOKABLE void open(const QString &topic, const QString &language);
    Q_INVOKABLE void openSite(const QString &page, const QString &language);
Q_SIGNALS:
    void openUrlRequested(const QUrl &url);
};

} // namespace bosun
