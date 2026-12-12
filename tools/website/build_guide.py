#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Paul Woisard
# SPDX-License-Identifier: GPL-3.0-or-later
"""Build the help centre pages of the website from fragments.

Source of truth: tools/website/guide/guide.json (the tree: parcours and pages, titles in the four languages) and
tools/website/guide/pages/<page>.<lang>.html (the content of each page in each language; index.<lang>.html is the
introduction of the hub). The output is committed: site/guide.html (the hub), site/guide/<parcours>/<page>.html and
site/guide/search-index.json. `build_guide.py --check` fails when the committed files differ from what the sources
produce (tools/test_build_guide.py runs it). Only the Python standard library is used.

Fragments may contain `{{root}}` (the path back to site/), <h2> headings (they make the "On this page" list) and
callout blocks:
    <div class="callout tip|warning|important|linux|windows"><p class="callout-title">...</p><p>...</p></div>
"""
import argparse
import html
import json
import re
import sys
from pathlib import Path

LANGUAGES = ('en', 'fr', 'de', 'es')
HERE = Path(__file__).resolve().parent
SOURCES = HERE / 'guide'
SITE = HERE.parents[1] / 'site'
SITE_URL = 'https://galleoncore.xyz'
SEARCH_TEXT_LIMIT = 6000

STRINGS = {
    'guide': dict(en='User guide', fr='Guide d’utilisation', de='Benutzerhandbuch', es='Guía de uso'),
    'title_suffix': dict(en='GalleonCore', fr='GalleonCore', de='GalleonCore', es='GalleonCore'),
    'description': dict(
        en='How to use Bosun, the settings application of GalleonCore.',
        fr='Comment utiliser Bosun, l’application de réglages de GalleonCore.',
        de='So benutzen Sie Bosun, die Einstellungs-App von GalleonCore.',
        es='Cómo usar Bosun, la aplicación de ajustes de GalleonCore.'),
    'skip': dict(en='Skip to the content', fr='Aller au contenu', de='Zum Inhalt springen', es='Ir al contenido'),
    'menu': dict(en='Guide menu', fr='Menu du guide', de='Menü des Handbuchs', es='Menú de la guía'),
    'search': dict(en='Search the guide', fr='Rechercher dans le guide', de='Im Handbuch suchen', es='Buscar en la guía'),
    'search_hint': dict(en='Type a word', fr='Tapez un mot', de='Wort eingeben', es='Escriba una palabra'),
    'no_result': dict(en='Nothing found.', fr='Aucun résultat.', de='Nichts gefunden.', es='No se encontró nada.'),
    'breadcrumb': dict(en='Breadcrumb', fr='Fil d’Ariane', de='Brotkrümelpfad', es='Ruta de navegación'),
    'on_this_page': dict(en='On this page', fr='Sur cette page', de='Auf dieser Seite', es='En esta página'),
    'previous': dict(en='Previous', fr='Précédent', de='Zurück', es='Anterior'),
    'next': dict(en='Next', fr='Suivant', de='Weiter', es='Siguiente'),
    'pages': dict(en='Pages', fr='Pages', de='Seiten', es='Páginas'),
    'soon': dict(en='Coming soon.', fr='Bientôt disponible.', de='Demnächst verfügbar.', es='Próximamente.'),
    'close': dict(en='Close', fr='Fermer', de='Schließen', es='Cerrar'),
    'screenshot': dict(en='Screenshot, enlarged', fr='Capture d’écran agrandie', de='Vergrößerter Screenshot', es='Captura de pantalla ampliada'),
    'home': dict(en='Home', fr='Accueil', de='Startseite', es='Inicio'),
}
FOOTER = '''    <footer class="legal-links">
      <a href="{root}index.html"><span lang="en">Home</span><span lang="fr">Accueil</span><span lang="de">Startseite</span><span lang="es">Inicio</span></a>
      <a href="{root}privacy.html"><span lang="en">Privacy</span><span lang="fr">Confidentialité</span><span lang="de">Datenschutz</span><span lang="es">Privacidad</span></a>
      <a href="{root}terms.html"><span lang="en">Terms of use</span><span lang="fr">CGU</span><span lang="de">Nutzungsbedingungen</span><span lang="es">Condiciones de uso</span></a>
      <button type="button" data-open-privacy-choices><span lang="en">Privacy choices</span><span lang="fr">Choix de confidentialité</span><span lang="de">Datenschutzeinstellungen</span><span lang="es">Opciones de privacidad</span></button>
    </footer>'''


CURRENT = ' aria-current="page"'


def s(key, lang):
    return STRINGS[key][lang]


def esc(text):
    return html.escape(text, quote=True)


def localized(table):
    """data-* attributes that privacy-consent.js uses to localize a title or a label."""
    return ' '.join(f'data-{lang}="{esc(table[lang])}"' for lang in LANGUAGES)


def load_config(sources=SOURCES):
    config = json.loads((sources / 'guide.json').read_text(encoding='utf-8'))
    known = set(config['pages'])
    listed = [page for parcours in config['parcours'] for page in parcours['pages']]
    if sorted(listed) != sorted(known) or len(listed) != len(set(listed)):
        raise ValueError('guide.json: every page must belong to exactly one parcours')
    return config


def page_order(config):
    return [(parcours, page) for parcours in config['parcours'] for page in parcours['pages']]


def page_url(parcours, page):
    return f'guide/{parcours["id"]}/{page}.html'


def read_fragment(name, lang, sources=SOURCES):
    return (sources / 'pages' / f'{name}.{lang}.html').read_text(encoding='utf-8').strip()


def slugify(text):
    plain = re.sub(r'<[^>]+>', '', html.unescape(text)).lower()
    return re.sub(r'[^\w]+', '-', plain, flags=re.U).strip('-') or 'section'


def number_headings(body, lang):
    """Give every <h2> an id (suffixed with the language, like the older guide) and return (body, [(id, text)])."""
    used, found = set(), []

    def one(match):
        attrs, inner = match.group(1), match.group(2)
        given = re.search(r'\bid="([^"]+)"', attrs)
        base = given.group(1) if given else f'{slugify(inner)}-{lang}'
        name, n = base, 2
        while name in used:
            name, n = f'{base}-{n}', n + 1
        used.add(name)
        found.append((name, re.sub(r'<[^>]+>', '', inner).strip()))
        return f'<h2 id="{name}">{inner}</h2>' if not given else match.group(0)

    return re.sub(r'<h2([^>]*)>(.*?)</h2>', one, body, flags=re.S), found


def zoomable(body):
    """Wrap each guide screenshot in a link to the picture itself: it opens without JavaScript, and guide.js shows it enlarged."""
    return re.sub(r'(<img class="guide-shot" src="([^"]+)"[^>]*>)', r'<a class="guide-zoom" href="\2">\1</a>', body)


def plain_text(body):
    text = re.sub(r'<[^>]+>', ' ', body)
    return re.sub(r'\s+', ' ', html.unescape(text)).strip()


def head(lang_titles, description, canonical, root):
    title = ' · '.join([lang_titles['en'], 'GalleonCore'])
    localized_titles = {lang: f'{lang_titles[lang]} · {s("title_suffix", lang)}' for lang in LANGUAGES}
    return f'''<!doctype html>
<!-- SPDX-FileCopyrightText: 2026 Paul Woisard -->
<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- Generated by tools/website/build_guide.py from tools/website/guide/: edit the sources, not this file. -->
<html lang="en" data-lang="en">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title data-localized="text" {localized(localized_titles)}>{esc(title)}</title>
  <meta name="description" content="{esc(description['en'])}" data-localized="content" {localized(description)}>
  <link rel="canonical" href="{SITE_URL}/{canonical}">
  <link rel="icon" href="{root}logo.svg" type="image/svg+xml">
  <link rel="icon" href="{root}favicon.ico" sizes="any">
  <link rel="apple-touch-icon" href="{root}apple-touch-icon.png" sizes="180x180">
  <link rel="stylesheet" href="{root}legal.css">
  <link rel="stylesheet" href="{root}guide/guide.css">
  <script src="{root}privacy-consent.js" defer></script>
  <script src="{root}guide/guide.js" defer></script>
</head>
<body class="legal-page guide-page">
  <a class="guide-skip" href="#guide-main">{'<span lang="en">'+s('skip','en')+'</span><span lang="fr">'+s('skip','fr')+'</span><span lang="de">'+s('skip','de')+'</span><span lang="es">'+s('skip','es')+'</span>'}</a>
  <div class="legal-wrap guide-wrap">
    <header class="legal-head">
      <a href="{root}index.html"><img src="{root}logo.svg" alt=""> GalleonCore</a>
      <select class="lang-toggle" data-legal-lang-select aria-label="Language / Langue / Sprache / Idioma"><option value="en">English</option><option value="fr">Français</option><option value="de">Deutsch</option><option value="es">Español</option></select>
    </header>
'''


def sidebar(config, current, root, lang):
    items = []
    for parcours in config['parcours']:
        links = ''.join(
            f'<li><a href="{root}{page_url(parcours, page)}"{CURRENT if page == current else ""}>'
            f'{esc(config["pages"][page]["title"][lang])}</a></li>' for page in parcours['pages'])
        body = f'<ul>{links}</ul>' if links else f'<p class="guide-soon">{esc(s("soon", lang))}</p>'
        items.append(f'<li><span class="guide-nav-title">{parcours["letter"]}. {esc(parcours["title"][lang])}</span>{body}</li>')
    return (f'<details class="guide-nav" data-guide-nav><summary>{esc(s("menu", lang))}</summary>'
            f'<nav aria-label="{esc(s("menu", lang))}"><ol>{"".join(items)}</ol></nav></details>')


def search_box(lang, root):
    return (f'<form class="guide-search" role="search" hidden data-guide-search data-index="{root}guide/search-index.json" '
            f'data-none="{esc(s("no_result", lang))}"><label for="guide-q-{lang}">{esc(s("search", lang))}</label>'
            f'<input id="guide-q-{lang}" type="search" autocomplete="off" placeholder="{esc(s("search_hint", lang))}">'
            f'<ul class="guide-results" aria-live="polite"></ul></form>')


def lightbox():
    """The dialog that shows a screenshot enlarged; its two labels follow the language like the rest of the page."""
    return ('  <dialog class="guide-lightbox" aria-label="' + esc(s('screenshot', 'en')) + '" data-localized="aria-label" ' + localized(STRINGS['screenshot'])
            + '><form method="dialog"><button aria-label="' + esc(s('close', 'en')) + '" data-localized="aria-label" ' + localized(STRINGS['close'])
            + '>×</button></form><img alt=""></dialog>\n')


def render_page(config, parcours, page, sources=SOURCES):
    root = '../../'
    order = page_order(config)
    index = next(i for i, (_, name) in enumerate(order) if name == page)
    canonical = page_url(parcours, page).removesuffix('.html')  # Cloudflare Pages serves clean URLs (the .html one answers 308)
    titles = config['pages'][page]['title']
    out = [head({lang: f'{titles[lang]} · {s("guide", lang)}' for lang in LANGUAGES}, STRINGS['description'], canonical, root)]
    out.append('    <main id="guide-main">\n')
    for lang in LANGUAGES:
        body, headings = number_headings(read_fragment(page, lang, sources), lang)
        body = zoomable(body.replace('{{root}}', root))
        toc = ''
        if len(headings) >= 2:
            toc = (f'<nav class="guide-toc" aria-label="{esc(s("on_this_page", lang))}"><p class="guide-toc-title">{esc(s("on_this_page", lang))}</p><ul>'
                   + ''.join(f'<li><a href="#{i}">{esc(t)}</a></li>' for i, t in headings) + '</ul></nav>')
        crumbs = (f'<nav class="guide-breadcrumb" aria-label="{esc(s("breadcrumb", lang))}"><ol>'
                  f'<li><a href="{root}guide.html">{esc(s("guide", lang))}</a></li>'
                  f'<li>{parcours["letter"]}. {esc(parcours["title"][lang])}</li>'
                  f'<li aria-current="page">{esc(titles[lang])}</li></ol></nav>')
        pager = []
        if index > 0:
            before = order[index - 1]
            pager.append(f'<a class="guide-prev" rel="prev" href="{root}{page_url(*before)}"><span>{esc(s("previous", lang))}</span> {esc(config["pages"][before[1]]["title"][lang])}</a>')
        if index + 1 < len(order):
            after = order[index + 1]
            pager.append(f'<a class="guide-next" rel="next" href="{root}{page_url(*after)}"><span>{esc(s("next", lang))}</span> {esc(config["pages"][after[1]]["title"][lang])}</a>')
        out.append(f'''      <article lang="{lang}">
        {search_box(lang, root)}
        <div class="guide-layout">
          <aside>{sidebar(config, page, root, lang)}</aside>
          <div class="guide-content">
            {crumbs}
            <h1>{esc(titles[lang])}</h1>
            {toc}
            {body}
            <div class="guide-pager">{"".join(pager)}</div>
          </div>
        </div>
      </article>
''')
    out.append('    </main>\n' + FOOTER.format(root=root) + '\n  </div>\n' + lightbox() + '</body>\n</html>\n')
    return ''.join(out)


def render_hub(config, sources=SOURCES):
    root = ''
    out = [head({lang: s('guide', lang) for lang in LANGUAGES}, STRINGS['description'], 'guide', root)]
    out.append('    <main id="guide-main">\n')
    for lang in LANGUAGES:
        cards = []
        for parcours in config['parcours']:
            links = ''.join(f'<li><a href="{page_url(parcours, page)}">{esc(config["pages"][page]["title"][lang])}</a></li>' for page in parcours['pages'])
            body = f'<ul>{links}</ul>' if links else f'<p class="guide-soon">{esc(s("soon", lang))}</p>'
            cards.append(f'<section class="guide-card"><h2><span class="guide-letter" aria-hidden="true">{parcours["letter"]}</span> {esc(parcours["title"][lang])}</h2>'
                         f'<p>{esc(parcours["summary"][lang])}</p>{body}</section>')
        out.append(f'''      <article lang="{lang}">
        <h1>{esc(s("guide", lang))}</h1>
        {read_fragment("index", lang, sources)}
        {search_box(lang, root)}
        <div class="guide-cards">{"".join(cards)}</div>
      </article>
''')
    legacy = {f'{page}-{lang}': page_url(parcours, page) for parcours, page in page_order(config) for lang in LANGUAGES}
    out.append('    </main>\n' + FOOTER.format(root=root) + '\n  </div>\n')
    out.append(f'  <script type="application/json" id="guide-legacy-anchors">{json.dumps(legacy, sort_keys=True)}</script>\n</body>\n</html>\n')
    return ''.join(out)


def render_search_index(config, sources=SOURCES):
    entries = []
    for parcours, page in page_order(config):
        entry = {'url': page_url(parcours, page), 'title': {}, 'parcours': {}, 'text': {}}
        for lang in LANGUAGES:
            entry['title'][lang] = config['pages'][page]['title'][lang]
            entry['parcours'][lang] = parcours['title'][lang]
            entry['text'][lang] = plain_text(read_fragment(page, lang, sources))[:SEARCH_TEXT_LIMIT]
        entries.append(entry)
    return json.dumps(entries, ensure_ascii=False, indent=1, sort_keys=True) + '\n'


def build(sources=SOURCES):
    """Every generated file as {path relative to site/: content}."""
    config = load_config(sources)
    files = {'guide.html': render_hub(config, sources), 'guide/search-index.json': render_search_index(config, sources)}
    for parcours, page in page_order(config):
        files[page_url(parcours, page)] = render_page(config, parcours, page, sources)
    return files


def stale_pages(files, site=SITE):
    """Generated-looking pages under site/guide/ that the sources no longer produce."""
    page_dir = site / 'guide'
    found = (path.relative_to(site).as_posix() for path in sorted(page_dir.glob('*/*.html'))) if page_dir.is_dir() else ()
    return [name for name in found if name not in files]


def differences(files, site=SITE):
    bad = []
    for name, content in sorted(files.items()):
        path = site / name
        if not path.is_file() or path.read_text(encoding='utf-8') != content:
            bad.append(name)
    return bad + [f'{name} (no longer generated)' for name in stale_pages(files, site)]


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument('--check', action='store_true', help='fail when the committed files are not what the sources produce')
    args = parser.parse_args(argv)
    files = build()
    if args.check:
        bad = differences(files)
        if bad:
            print('out of date (run tools/website/build_guide.py):', *bad, sep='\n  ', file=sys.stderr)
            return 1
        return 0
    for name, content in files.items():
        path = SITE / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(content, encoding='utf-8')
    for name in stale_pages(files):
        (SITE / name).unlink()
    return 0


if __name__ == '__main__':
    sys.exit(main())
