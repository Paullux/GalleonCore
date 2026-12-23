# SPDX-FileCopyrightText: 2026 Paul Woisard
# SPDX-License-Identifier: GPL-3.0-or-later
"""The user guide (site/guide.html and site/guide/**), published without a link to it for now.

Every page has four articles (the four languages of the site) that say the same thing: the same sections, the same pictures, each picture present and described.
The pages are not linked from the other pages nor listed in the sitemap, and they ask search engines not to index them, until the owner decides to link them.
The pages are generated (tools/website/build_guide.py, tested by tools/test_build_guide.py); these tests check the result as a reader sees it.
"""
import json
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SITE = ROOT / 'site'
LANGUAGES = ('en', 'fr', 'de', 'es')
QUOTES = {'en': r'“([^”]{1,80})”', 'fr': r'«\s?([^»]{1,80}?)\s?»', 'de': r'„([^“]{1,80})“', 'es': r'“([^”]{1,80})”'}
# Quoted words that are not texts of Bosun: the tab that adds a theme and the word "plus" of the page that Bosun adds (its keys read NEXT > and < BACK).
NOT_LABELS = {'+', 'plus', 'Plus'}
PAGES = {path.relative_to(SITE).as_posix(): path.read_text(encoding='utf-8')
         for path in [SITE / 'guide.html', *sorted((SITE / 'guide').glob('*/*.html'))]}


def articles(html):
    return {lang: body for lang, body in re.findall(r'<article lang="(\w+)">(.*?)</article>', html, flags=re.S)}


def section_ids(body, lang):
    return re.findall(r'<h2 id="([\w-]+)-' + lang + r'(?:-\d+)?">', body)


class GuidePageTests(unittest.TestCase):
    def test_there_is_a_hub_and_pages(self):
        self.assertIn('guide.html', PAGES)
        self.assertGreaterEqual(len(PAGES), 8)

    def test_the_four_languages_have_the_same_number_of_sections(self):
        for name, html in PAGES.items():
            found = articles(html)
            self.assertEqual(sorted(found), sorted(LANGUAGES), name)
            reference = len(section_ids(found['en'], 'en'))
            for lang in LANGUAGES:
                self.assertEqual(len(section_ids(found[lang], lang)), reference, (name, lang))

    def test_every_link_of_the_contents_leads_to_a_section_of_its_language(self):
        for name, html in PAGES.items():
            for lang, body in articles(html).items():
                targets = re.findall(r'<li><a href="#([\w-]+)">', body)
                self.assertEqual(sorted(targets), sorted(re.findall(r'<h2 id="([\w-]+)">', body)) if targets else [], (name, lang))

    def test_every_picture_exists_in_every_language_with_a_description(self):
        total = 0
        for name, html in PAGES.items():
            pictures = {}
            for lang, body in articles(html).items():
                found = re.findall(r'<img class="guide-shot" src="([^"]+)"[^>]*alt="([^"]+)"', body)
                pictures[lang] = [source for source, _ in found]
                for source, alt in found:
                    self.assertTrue((SITE / name).parent.joinpath(source).resolve().is_file(), (name, source))
                    self.assertGreater(len(alt), 10, (name, source))
            for lang in LANGUAGES:
                self.assertEqual(pictures[lang], pictures['en'], (name, lang))
            total += len(pictures['en'])
        self.assertGreaterEqual(total, 5)

    def test_every_quoted_label_is_a_text_of_bosun_in_the_language_of_the_article(self):
        translations = {lang: json.loads((ROOT / 'bosun' / 'translations' / f'{lang}.json').read_text(encoding='utf-8')) for lang in LANGUAGES}
        for name, html in PAGES.items():
            for lang, body in articles(html).items():
                # Some texts of Bosun are written in French in the source (the French text is then the key of every translation file).
                known = set(translations[lang].values()) | (set(translations['en']) | set(translations['fr']) if lang in ('en', 'fr') else set())
                for quoted in re.findall(QUOTES[lang], re.sub(r'<[^>]+>', '', body)):
                    self.assertTrue(quoted in known or quoted in NOT_LABELS, (name, lang, quoted))

    def test_the_guide_is_public_indexed_listed_and_linked_from_every_other_page(self):
        sitemap = (SITE / 'sitemap.xml').read_text(encoding='utf-8')
        for name, html in PAGES.items():
            self.assertNotIn('noindex', html, name)
            self.assertIn(f'<loc>https://galleoncore.xyz/{name.removesuffix(".html")}</loc>', sitemap, name)
        for other in SITE.glob('*.html'):
            if other.name != 'guide.html':
                # 404.html is served at any depth, so it links the guide from the root: href="/guide.html".
                link = 'href="/guide.html"' if other.name == '404.html' else 'href="guide.html"'
                self.assertIn(link, other.read_text(encoding='utf-8'), other.name)

    def test_the_guide_pages_load_nothing_from_another_site(self):
        for name, html in PAGES.items():
            self.assertEqual(re.findall(r'src="(https?://[^"]+)"', html), [], name)
            outside = re.findall(r'href="(https?://[^"]+)"', html.replace('rel="canonical" href="https://galleoncore.xyz', ''))
            # Only links the reader follows by choice, and only to the project's own repository (reporting a problem).
            self.assertEqual([u for u in outside if not u.startswith('https://github.com/Paullux/GalleonCore/')], [], name)

if __name__ == '__main__':
    unittest.main()
