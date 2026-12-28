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


class CrawlersTests(unittest.TestCase):
    def sitemap_urls(self):
        return re.findall(r'<loc>https://galleoncore\.xyz/([^<]*)</loc>', (SITE / 'sitemap.xml').read_text(encoding='utf-8'))

    def test_every_page_of_the_site_is_in_the_sitemap(self):
        listed = set(self.sitemap_urls())
        for path in SITE.rglob('*.html'):
            name = path.relative_to(SITE).with_suffix('').as_posix()
            if name == '404':  # the answer to unknown addresses, not a page to index
                continue
            self.assertIn('' if name == 'index' else name, listed, name)

    def test_every_address_of_the_sitemap_is_a_page_of_the_site(self):
        for name in self.sitemap_urls():
            self.assertTrue((SITE / f'{name or "index"}.html').exists(), name)

    def test_the_sitemap_lists_no_address_twice(self):
        urls = self.sitemap_urls()
        self.assertEqual(len(urls), len(set(urls)))

    def test_the_copy_of_the_sitemap_under_another_name_is_the_same_file(self):
        # sitemap-full.xml exists only to tell, in Google Search Console, an address stuck in a past failure from a file Google cannot read: it must
        # never drift from sitemap.xml. Delete both this test and the copy once the question is settled.
        self.assertEqual((SITE / 'sitemap-full.xml').read_bytes(), (SITE / 'sitemap.xml').read_bytes())

    def test_robots_txt_lets_every_crawler_in_search_engines_and_ai_alike_and_names_the_sitemap(self):
        robots = (SITE / 'robots.txt').read_text(encoding='utf-8')
        lines = [line.strip() for line in robots.splitlines() if line.strip() and not line.startswith('#')]
        self.assertEqual(lines, ['User-agent: *', 'Allow: /', 'Sitemap: https://galleoncore.xyz/sitemap.xml'])

    def test_no_page_asks_crawlers_to_stay_away(self):
        for path in SITE.rglob('*.html'):
            self.assertNotRegex(path.read_text(encoding='utf-8'), r'(?i)<meta[^>]+name="(robots|googlebot)"', path.name)


class LanguageTests(unittest.TestCase):
    script = (SITE / 'privacy-consent.js').read_text(encoding='utf-8')

    def test_the_home_page_has_no_language_code_of_its_own(self):
        self.assertNotIn('galleoncore-lang', read('index'))
        self.assertNotIn('id="lang-select"', read('index'))

    def test_the_language_of_a_link_from_bosun_is_kept_for_the_guide_pages_of_the_tab_and_not_saved_on_the_site(self):
        self.assertIn('sessionStorage.setItem(tabKey, requestedLanguage)', self.script)
        self.assertNotRegex(self.script, r'localStorage\.setItem\([^)]*requestedLanguage')
        self.assertIn('document.body.classList.contains("guide-page")', self.script)
        self.assertIn('inGuide ? stored(sessionStorage, tabKey) : null', self.script)

    def test_a_page_that_is_not_part_of_the_guide_ends_the_language_of_the_link(self):
        self.assertRegex(self.script, r'if \(!inGuide\) \{\s*try \{ sessionStorage\.removeItem\(tabKey\)')

    def test_the_priority_is_address_then_guide_tab_then_saved_then_browser(self):
        order = [self.script.index(part) for part in ('requestedLanguage ||', 'stored(sessionStorage, tabKey)', 'stored(localStorage, "galleoncore-lang")', '? browserLanguage')]
        self.assertEqual(order, sorted(order))

    def test_choosing_a_language_in_the_select_saves_it_and_ends_the_language_of_the_link(self):
        change = self.script[self.script.index('select.addEventListener("change"'):]
        self.assertLess(change.index('localStorage.setItem("galleoncore-lang"'), change.index('sessionStorage.removeItem(tabKey)'))


class NotFoundPageTests(unittest.TestCase):
    def test_the_page_is_the_output_of_the_generator(self):
        source = read('404')
        self.assertEqual(chrome.apply_to_not_found(source), source)

    def test_every_address_in_it_starts_at_the_root_because_it_is_served_at_any_depth(self):
        source = read('404')
        for attribute in re.findall(r'\b(?:href|src)="([^"]*)"', source):
            self.assertTrue(attribute.startswith(('/', 'https://')), attribute)

    def test_the_addresses_it_gives_exist(self):
        for target in re.findall(r'href="/([\w-]+\.html)"', read('404')):
            self.assertTrue((SITE / target).exists(), target)

    def test_it_has_a_title_and_a_heading_in_four_languages_and_the_shared_bars(self):
        source = read('404')
        self.assertEqual(source.count('<h1'), 1)
        for lang in chrome.LANGUAGES:
            self.assertIn(f'data-{lang}="', source[source.index('<title'):].split('>', 1)[0])
        self.assertIn('class="site-bar"', source)
        self.assertIn('class="site-dock"', source)
        self.assertIn('data-legal-lang-select', source)


class HomeHeroTests(unittest.TestCase):
    def keys(self):
        return re.findall(r'<a class="hx-key" data-k="(\d+)" href="([^"]+)"', read('index'))

    def test_the_photo_has_twelve_clickable_keys_with_a_description_each(self):
        keys = self.keys()
        self.assertEqual([k for k, _ in keys], [str(n) for n in range(12)])
        bodies = re.findall(r'<div class="hx-tipbody" data-k="(\d+)">', read('index'))
        self.assertEqual(bodies, [k for k, _ in keys])

    def test_every_key_leads_to_a_page_or_a_section_that_exists(self):
        for _, href in self.keys():
            if href.startswith('https://'):
                self.assertTrue(href.startswith('https://github.com/Paullux/GalleonCore/'), href)
                continue
            page, _, fragment = href.partition('#')
            target = page[:-5] if page.endswith('.html') else 'index'
            self.assertTrue((SITE / f'{target}.html').exists() or page.startswith('guide'), href)
            if fragment:
                self.assertIn(fragment, ids(read(target)), href)

    def test_every_key_and_description_is_written_in_four_languages(self):
        for key in re.findall(r'<a class="hx-key".*?</a>', read('index'), re.S):
            for lang in chrome.LANGUAGES:
                self.assertIn(f'data-{lang}="', key)
        for body in re.findall(r'<div class="hx-tipbody".*?</div>', read('index'), re.S):
            for lang in chrome.LANGUAGES:
                self.assertIn(f'<span lang="{lang}">', body)

    def test_the_install_cards_lead_to_cards_of_the_install_page(self):
        for target in re.findall(r'class="hx-os" href="install.html#([\w-]+)"', read('index')):
            self.assertIn(f'id="{target}"', read('install'), target)

    def test_the_language_select_of_every_page_that_has_one_is_handled_by_the_shared_script(self):
        script = (SITE / 'privacy-consent.js').read_text(encoding='utf-8')
        condition = re.search(r'if \((document\.body\.classList\.contains\("legal-page"\).*?)\) \{\n    var languages', script, re.S).group(1)
        self.assertIn('[data-legal-lang-select]', condition)
        for page in SPLIT:
            self.assertIn('data-legal-lang-select', read(page), page)

    def test_the_home_page_offers_the_video_since_it_moved_to_its_own_page(self):
        self.assertIn('<a class="hx-btn secondary" href="presentation.html">', read('index'))

    def test_the_picture_is_kept_with_its_provenance(self):
        self.assertTrue((SITE / 'hero-keyboard.webp').exists())
        assets = (SITE.parent / 'ASSETS.md').read_text(encoding='utf-8')
        self.assertIn('site/hero-keyboard.webp', assets)
        self.assertIn('Ultra-photorealistic commercial product photography', assets)


class AppImageInstallTests(unittest.TestCase):
    """The AppImage card must say, near its buttons, that the udev rules are required (without them the keyboard is not reachable)."""

    PAGE = read('install')
    ROOT = SITE.parent

    def card(self):
        start = self.PAGE.index('id="install-appimage"')
        return self.PAGE[start:self.PAGE.index('</article>', start)]

    def test_the_card_says_in_four_languages_that_the_host_integration_comes_first(self):
        card = self.card()
        for words in ('Required first', 'Étape obligatoire d’abord', 'Zuerst zwingend', 'Primero, obligatorio'):
            self.assertIn(words, card)
        self.assertIn('href="#appimage-steps"', card)

    def test_the_host_integration_button_comes_before_the_appimage_button(self):
        actions = self.card().split('class="actions"')[1]
        self.assertLess(actions.index('host-integration.tar.gz'), actions.index('.AppImage"'))

    def test_the_steps_are_there_and_use_the_scripts_of_the_archive(self):
        steps = self.PAGE[self.PAGE.index('id="appimage-steps"'):]
        steps = steps[:steps.index('</ol>')]
        self.assertEqual(steps.count('<li>'), 6)
        for command in ('tar -xzf GalleonCore-host-integration.tar.gz', 'sudo ./install-hardware-rules.sh',
                        'chmod +x GalleonCore-*.AppImage', './install-user-service.sh', 'systemctl --user enable --now galleond.service'):
            self.assertIn(command, steps)
        for script in ('install-hardware-rules.sh', 'install-user-service.sh'):
            self.assertTrue((self.ROOT / 'tools/packaging/appimage' / script).is_file(), script)
        workflow = (self.ROOT / '.github/workflows/linux-packages.yml').read_text(encoding='utf-8')
        self.assertIn('GalleonCore-host-integration.tar.gz', workflow)

    def test_every_step_is_written_in_the_four_languages(self):
        steps = self.PAGE[self.PAGE.index('id="appimage-steps"'):]
        steps = steps[:steps.index('</div>')]
        for language in ('en', 'fr', 'de', 'es'):
            self.assertEqual(steps.count(f'<span lang="{language}">'), 8, language)  # the title, six steps and the closing note


class AppImageDocsAlignedTests(unittest.TestCase):
    """The four READMEs and the four languages of the guide give the same AppImage steps as the Install page."""

    ROOT = SITE.parent
    COMMANDS = ('tar -xzf GalleonCore-host-integration.tar.gz', 'sudo ./install-hardware-rules.sh',
                'chmod +x GalleonCore-*.AppImage', 'install-user-service.sh', 'systemctl --user enable --now galleond.service')

    def test_every_readme_has_the_appimage_steps(self):
        for name in ('README.md', 'README.fr.md', 'README.de.md', 'README.es.md'):
            text = (self.ROOT / name).read_text(encoding='utf-8')
            for command in self.COMMANDS:
                self.assertIn(command, text, name)

    def test_the_guide_has_the_appimage_steps_in_every_language(self):
        for language in ('en', 'fr', 'de', 'es'):
            text = (self.ROOT / f'tools/website/guide/pages/install.{language}.html').read_text(encoding='utf-8')
            for command in self.COMMANDS:
                self.assertIn(command, text, language)


if __name__ == '__main__':
    unittest.main()
