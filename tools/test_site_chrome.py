# SPDX-FileCopyrightText: 2026 Paul Woisard
# SPDX-License-Identifier: GPL-3.0-or-later
"""The top bar and the bottom tab dock are the same on every page of the website."""
import html
import re
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent / 'website'))
import site_chrome as chrome  # noqa: E402

SITE = chrome.SITE
GUIDE_PAGES = ['guide.html'] + sorted(str(p.relative_to(SITE)) for p in (SITE / 'guide').rglob('*.html'))
ALL_PAGES = list(chrome.PAGES) + GUIDE_PAGES


def read(name):
    return (SITE / name).read_text(encoding='utf-8')


def block(source, marks):
    start, end = source.index(marks[0]), source.index(marks[1])
    return source[start:end]


def dock_of(name):
    """The dock of a page with its root prefix and its current tab removed, so the pages can be compared."""
    depth = name.count('/')
    text = block(read(name), chrome.DOCK_MARKS).replace(chrome.CURRENT, '')
    return text.replace('"' + '../' * depth, '"') if depth else text


def hrefs(markup):
    return re.findall(r'href="([^"]+)"', markup)


def luminance(colour):
    r, g, b = (int(colour.lstrip('#')[i:i + 2], 16) / 255 for i in (0, 2, 4))
    lin = lambda c: c / 12.92 if c <= 0.03928 else ((c + 0.055) / 1.055) ** 2.4
    return 0.2126 * lin(r) + 0.7152 * lin(g) + 0.0722 * lin(b)


def contrast(a, b):
    high, low = sorted((luminance(a), luminance(b)), reverse=True)
    return (high + 0.05) / (low + 0.05)


class SiteChromeTests(unittest.TestCase):
    def test_every_page_has_exactly_one_top_bar_and_one_dock(self):
        for name in ALL_PAGES:
            source = read(name)
            for marks in (chrome.HEADER_MARKS, chrome.DOCK_MARKS):
                self.assertEqual([source.count(m) for m in marks], [1, 1], (name, marks))
            self.assertEqual(source.count('<header'), 1, name)
            self.assertEqual(source.count('<footer'), 1, name)

    def test_the_dock_is_identical_on_every_page_except_its_current_tab(self):
        reference = dock_of('index.html')
        for name in ALL_PAGES:
            self.assertEqual(dock_of(name), reference, name)

    def test_the_dock_lists_the_tabs_in_the_order_the_owner_asked_for(self):
        tabs = re.findall(r'<a href="([^"]+)"', block(read('index.html'), chrome.DOCK_MARKS))
        self.assertEqual(tabs, ['https://github.com/Paullux/GalleonCore/', 'keys-fx.html', 'themes.html', 'openrgb.html',
                                'key-signals.html', 'guide.html', 'about.html#how-made', 'privacy.html', 'terms.html'])
        self.assertRegex(block(read('index.html'), chrome.DOCK_MARKS), r'<button type="button" data-open-privacy-choices>.*?</button></nav>')

    def test_each_dock_tab_is_named_after_the_page_it_opens(self):
        names = {'keys-fx.html': 'Keyboard effects', 'themes.html': 'Themes', 'openrgb.html': 'OpenRGB', 'key-signals.html': 'The pipe',
                 'guide.html': 'Guide', 'about.html#how-made': 'How it’s made', 'privacy.html': 'Privacy', 'terms.html': 'Terms of use',
                 'https://github.com/Paullux/GalleonCore/': 'Source code'}
        dock = block(read('index.html'), chrome.DOCK_MARKS)
        for href, name in names.items():
            self.assertRegex(dock, re.escape(f'<a href="{href}"') + r'[^>]*><span lang="en">' + re.escape(name) + '</span>', href)

    def test_each_top_bar_entry_is_named_after_the_page_it_opens(self):
        names = {'index.html': 'Home', 'install.html': 'Install', 'news.html': 'What’s new', 'status.html': 'Status & tech', 'about.html': 'About',
                 'presentation.html': 'Presentation', 'keys-fx.html': 'Keyboard effects', 'themes.html': 'Themes', 'openrgb.html': 'OpenRGB',
                 'key-signals.html': 'The pipe', 'guide.html': 'Guide'}
        bar = block(read('index.html'), chrome.HEADER_MARKS)
        for href, name in names.items():
            self.assertRegex(bar, re.escape(f'<a class="sc-link" href="{href}"') + r'[^>]*><span lang="en">' + re.escape(html.escape(name, quote=True)) + '</span>'
                             if href in ('index.html', 'install.html', 'news.html', 'status.html', 'about.html')
                             else re.escape(f'<a href="{href}"') + r'[^>]*><span lang="en">' + re.escape(name) + '</span>', href)

    def test_the_dock_carries_the_disclaimer_and_the_credits_in_four_languages(self):
        for table in (chrome.DISCLAIMER, chrome.CREDITS):
            for lang, text in table.items():
                self.assertIn(f'<span lang="{lang}">{chrome.esc(text)}</span>', read('keys-fx.html'))

    def test_every_label_exists_in_the_four_languages(self):
        tables = [label for _, _, label in chrome.NAV + chrome.DISCOVER + chrome.DOCK]
        tables += [chrome.PRIVACY_CHOICES, chrome.DISCLAIMER, chrome.CREDITS, *chrome.LABELS.values()]
        for table in tables:
            self.assertEqual(sorted(table), sorted(chrome.LANGUAGES), table)
            self.assertTrue(all(text.strip() for text in table.values()), table)

    def test_each_page_marks_its_own_tab_as_current_once(self):
        expected = {'index.html': None, 'install.html': None, 'news.html': None, 'presentation.html': None, 'status.html': None,
                    'about.html': 'about.html#how-made', 'keys-fx.html': 'keys-fx.html', 'themes.html': 'themes.html', 'theme-format.html': 'themes.html',
                    'openrgb.html': 'openrgb.html', 'key-signals.html': 'key-signals.html', 'privacy.html': 'privacy.html',
                    'terms.html': 'terms.html'}
        expected.update({name: 'guide.html' for name in GUIDE_PAGES})
        for name, tab in expected.items():
            current = re.findall(r'<a href="([^"]+)" aria-current="page">', block(read(name), chrome.DOCK_MARKS))
            depth = name.count('/')
            self.assertEqual([c.removeprefix('../' * depth) for c in current], [tab] if tab else [], name)

    def test_the_top_bar_stays_outside_the_page_wrapper_so_it_spans_the_whole_width(self):
        for name in ALL_PAGES:
            source = read(name)
            wrapper = source.find('class="legal-wrap')
            if wrapper >= 0:
                self.assertLess(source.index(chrome.HEADER_MARKS[0]), wrapper, name)

    def test_every_link_of_the_bar_and_the_dock_reaches_a_page_that_exists(self):
        for name in ALL_PAGES:
            source = read(name)
            for marks in (chrome.HEADER_MARKS, chrome.DOCK_MARKS):
                for href in hrefs(block(source, marks)):
                    if href.startswith('https://'):
                        continue
                    target = (SITE / name).parent / href.split('#')[0]
                    self.assertTrue(target.exists(), (name, href))

    def test_the_language_selector_has_one_hook_only(self):
        self.assertIn('id="lang-select"', read('index.html'))
        self.assertNotIn('data-legal-lang-select', read('index.html'))
        for name in ALL_PAGES[1:]:
            source = read(name)
            self.assertIn('data-legal-lang-select', source, name)
            self.assertNotIn('id="lang-select"', source, name)

    def test_the_committed_pages_are_what_the_generator_writes(self):
        self.assertEqual(chrome.main(['--check']), 0)

    def test_the_pages_load_the_shared_style_and_script(self):
        for name in ALL_PAGES:
            source = read(name)
            self.assertIn('chrome.css"', source, name)
            self.assertIn('chrome.js"', source, name)

    def test_the_palette_keeps_the_text_readable(self):
        css = (SITE / 'chrome.css').read_text(encoding='utf-8')
        colours = dict(re.findall(r'--(\w[\w-]*): (#[0-9A-Fa-f]{6})', css))
        for text in ('ink', 'muted', 'amber'):
            for background in ('page', 'bar', 'panel'):
                self.assertGreaterEqual(contrast(colours[text], colours[background]), 4.5, (text, background))
        self.assertGreaterEqual(contrast(colours['amber-ink'], colours['amber']), 4.5)


if __name__ == '__main__':
    unittest.main()
