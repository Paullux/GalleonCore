# SPDX-FileCopyrightText: 2026 Paul Woisard
# SPDX-License-Identifier: GPL-3.0-or-later
"""The home page was split into pages: the sections are where the site says they are, and no link is left dangling."""
import re
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent / 'website'))
import site_chrome as chrome  # noqa: E402

SITE = chrome.SITE
SPLIT = {'install': ['downloads', 'firmware'], 'news': ['new-in-100', 'new-in-030', 'new-in-023', 'new-in-021', 'new-in-020'],
         'presentation': ['previews'], 'status': ['status', 'architecture', 'build', 'quality'], 'about': ['how-made', 'credits']}
STAYS_HOME = ['goals', 'lighting', 'initial-pages']
SITE_PAGES = ['index'] + list(SPLIT)


def read(name):
    return (SITE / f'{name}.html').read_text(encoding='utf-8')


def ids(source):
    return set(re.findall(r'\bid="([^"]+)"', source))


class SitePagesTests(unittest.TestCase):
    def test_each_section_is_on_the_page_the_navigation_names(self):
        for page, sections in SPLIT.items():
            for section in sections:
                self.assertIn(f'<section class="wrap" id="{section}"', read(page), (page, section))
                self.assertNotIn(f'id="{section}"', read('index'), section)

    def test_the_home_page_keeps_the_sections_that_have_no_page_of_their_own(self):
        for section in STAYS_HOME:
            self.assertIn(f'id="{section}"', read('index'), section)

    def test_every_old_link_to_a_moved_section_is_redirected_to_its_new_page(self):
        script = re.search(r'var pages = \{(.*?)\};', read('index'), re.S).group(1)
        redirected = dict(re.findall(r'"([\w-]+)": "(\w+)"', script))
        self.assertEqual(redirected, {section: page for page, sections in SPLIT.items() for section in sections})

    def test_the_redirect_keeps_the_language_parameter_of_a_link_from_bosun(self):
        self.assertIn('location.search', re.search(r'location\.replace\((.*?)\);', read('index')).group(1))

    def test_no_link_to_a_page_of_the_site_points_at_a_section_that_is_missing(self):
        for page in SITE_PAGES:
            source = read(page)
            for target, fragment in re.findall(r'href="(?:(\w[\w-]*)\.html)?#([\w-]+)"', source):
                destination = target or page
                if (SITE / f'{destination}.html').exists():
                    self.assertIn(fragment, ids(read(destination)) | {'top'}, (page, destination, fragment))

    def test_each_new_page_has_one_title_and_a_description_in_four_languages(self):
        for page in SPLIT:
            source = read(page)
            self.assertEqual(source.count('<h1'), 1, page)
            for tag in ('<title ', '<meta name="description" '):
                line = source[source.index(tag):].split('>', 1)[0]
                for lang in chrome.LANGUAGES:
                    self.assertIn(f'data-{lang}="', line, (page, tag, lang))
            self.assertIn(f'<link rel="canonical" href="https://galleoncore.xyz/{page}">', source)

    def test_every_page_is_in_the_sitemap(self):
        sitemap = (SITE / 'sitemap.xml').read_text(encoding='utf-8')
        for page in SPLIT:
            self.assertIn(f'<loc>https://galleoncore.xyz/{page}</loc>', sitemap, page)

    def test_the_downloads_and_their_counters_are_on_the_install_page_only(self):
        self.assertIn('download-stats.js', read('install'))
        self.assertNotIn('download-stats.js', read('index'))

    def test_the_presentation_video_code_runs_on_the_page_that_has_the_video(self):
        self.assertIn('demo-video', read('presentation'))
        self.assertIn('document.querySelector(".demo-video")', read('presentation'))
        self.assertNotIn('demo-video-player', read('index'))


if __name__ == '__main__':
    unittest.main()
