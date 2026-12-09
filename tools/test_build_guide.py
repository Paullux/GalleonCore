# SPDX-FileCopyrightText: 2026 Paul Woisard
# SPDX-License-Identifier: GPL-3.0-or-later
"""The help centre generator (tools/website/build_guide.py): its output is what is committed, and the pages it writes are well formed."""
import json
import re
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent / 'website'))
import build_guide as guide  # noqa: E402


class GeneratorTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.files = guide.build()
        cls.config = guide.load_config()

    def test_the_committed_pages_are_what_the_sources_produce(self):
        self.assertEqual(guide.differences(self.files), [])

    def test_every_page_has_a_fragment_and_a_title_in_every_language(self):
        for page, entry in self.config['pages'].items():
            for lang in guide.LANGUAGES:
                self.assertTrue((guide.SOURCES / 'pages' / f'{page}.{lang}.html').is_file(), (page, lang))
                self.assertTrue(entry['title'][lang].strip(), (page, lang))

    def test_every_page_is_in_exactly_one_parcours(self):
        with tempfile.TemporaryDirectory() as tmp:
            broken = json.loads((guide.SOURCES / 'guide.json').read_text(encoding='utf-8'))
            broken['parcours'][0]['pages'].append('theme-tabs')
            (Path(tmp) / 'guide.json').write_text(json.dumps(broken), encoding='utf-8')
            with self.assertRaises(ValueError):
                guide.load_config(Path(tmp))

    def test_every_page_has_the_four_articles_a_breadcrumb_and_the_navigation(self):
        for name, content in self.files.items():
            if not name.startswith('guide/') or not name.endswith('.html'):
                continue
            self.assertEqual(re.findall(r'<article lang="(\w+)">', content), list(guide.LANGUAGES), name)
            self.assertEqual(content.count('class="guide-breadcrumb"'), 4, name)
            self.assertEqual(content.count('data-guide-nav'), 4, name)
            self.assertIn('<meta name="robots" content="noindex">', content, name)
            self.assertIn('href="#guide-main"', content, name)

    def test_the_previous_and_next_links_walk_through_every_page_in_order(self):
        order = [guide.page_url(parcours, page) for parcours, page in guide.page_order(self.config)]
        for position, url in enumerate(order):
            en = re.search(r'<article lang="en">(.*?)</article>', self.files[url], flags=re.S).group(1)
            prev = re.findall(r'rel="prev" href="\.\./\.\./([^"]+)"', en)
            nxt = re.findall(r'rel="next" href="\.\./\.\./([^"]+)"', en)
            self.assertEqual(prev, [order[position - 1]] if position else [], url)
            self.assertEqual(nxt, [order[position + 1]] if position + 1 < len(order) else [], url)

    def test_every_internal_link_and_picture_of_a_page_exists(self):
        for name, content in self.files.items():
            if not name.endswith('.html'):
                continue
            base = (guide.SITE / name).parent
            for target in re.findall(r'(?:href|src)="([^"#:]+)(?:#[^"]*)?"', content):
                if target.startswith('//'):
                    continue
                self.assertTrue((base / target).exists() or (base / target).resolve().relative_to(guide.SITE.resolve()).as_posix() in self.files, (name, target))

    def test_every_fragment_anchor_of_a_page_exists_in_its_article(self):
        for name, content in self.files.items():
            if not name.startswith('guide/') or not name.endswith('.html'):
                continue
            for body in re.findall(r'<article lang="\w+">(.*?)</article>', content, flags=re.S):
                ids = set(re.findall(r'\bid="([^"]+)"', body))
                for anchor in re.findall(r'href="#([^"]+)"', body):
                    self.assertIn(anchor, ids, (name, anchor))

    def test_the_search_index_covers_every_page_in_every_language(self):
        entries = json.loads(self.files['guide/search-index.json'])
        self.assertEqual([e['url'] for e in entries], [guide.page_url(p, n) for p, n in guide.page_order(self.config)])
        for entry in entries:
            for lang in guide.LANGUAGES:
                self.assertTrue(entry['text'][lang], (entry['url'], lang))
                self.assertLessEqual(len(entry['text'][lang]), guide.SEARCH_TEXT_LIMIT)

    def test_the_older_anchors_of_the_guide_lead_to_the_new_pages(self):
        table = json.loads(re.search(r'id="guide-legacy-anchors">(.*?)</script>', self.files['guide.html']).group(1))
        for old in ('window-en', 'theme-tabs-fr', 'keyboard-de', 'wallpapers-es', 'widgets-en', 'gaming-fr', 'screensavers-de', 'dials-es'):
            self.assertIn(table[old], self.files, old)

    def test_headings_get_a_unique_language_suffixed_id(self):
        body, found = guide.number_headings('<h2>One two</h2><h2>One two</h2><h2 id="own">Own</h2>', 'fr')
        self.assertEqual([i for i, _ in found], ['one-two-fr', 'one-two-fr-2', 'own'])
        self.assertIn('<h2 id="one-two-fr-2">', body)

    def test_a_screenshot_links_to_its_picture_so_it_opens_without_javascript(self):
        wrapped = guide.zoomable('<p><img class="guide-shot" src="a.png" width="1" alt="x"></p>')
        self.assertIn('<a class="guide-zoom" href="a.png"><img', wrapped)

    def test_every_article_has_one_h1_and_no_skipped_heading_level(self):
        for name, content in self.files.items():
            if not name.endswith('.html'):
                continue
            for lang, body in re.findall(r'<article lang="(\w+)">(.*?)</article>', content, flags=re.S):
                levels = [int(n) for n in re.findall(r'<h([1-6])[ >]', body)]
                self.assertEqual(levels.count(1), 1, (name, lang))
                for before, after in zip(levels, levels[1:]):
                    self.assertLessEqual(after, before + 1, (name, lang, levels))

    def test_ids_are_unique_in_a_page_and_every_label_points_to_an_existing_field(self):
        for name, content in self.files.items():
            if not name.endswith('.html'):
                continue
            ids = re.findall(r'\bid="([^"]+)"', content)
            self.assertEqual(sorted(ids), sorted(set(ids)), name)
            for target in re.findall(r'<label for="([^"]+)"', content):
                self.assertIn(target, ids, (name, target))

    def test_every_picture_declares_its_size_and_the_dialog_that_enlarges_it_is_labelled_in_every_language(self):
        for name, content in self.files.items():
            if not name.endswith('.html'):
                continue
            for tag in re.findall(r'<img class="guide-shot"[^>]*>', content):
                self.assertIn('width="', tag, name)
                self.assertIn('height="', tag, name)
            if name.startswith('guide/'):
                dialog = re.search(r'<dialog[^>]*>', content).group(0)
                for lang in guide.LANGUAGES:
                    self.assertIn(f'data-{lang}="', dialog, (name, lang))

    def test_a_page_that_is_no_longer_generated_is_reported(self):
        with tempfile.TemporaryDirectory() as tmp:
            site = Path(tmp)
            (site / 'guide' / 'start').mkdir(parents=True)
            (site / 'guide' / 'start' / 'old.html').write_text('x', encoding='utf-8')
            self.assertEqual(guide.stale_pages({}, site), ['guide/start/old.html'])


if __name__ == '__main__':
    unittest.main()
