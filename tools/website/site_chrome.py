#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Paul Woisard
# SPDX-License-Identifier: GPL-3.0-or-later
"""The top bar and the bottom tab dock shared by every page of the website.

One source for both, in the four languages. The static pages carry the generated markup between
`<!-- chrome:header -->` and `<!-- chrome:dock -->` markers; build_guide.py uses the same functions for the
guide. `site_chrome.py --check` fails when a committed page differs from what this file produces,
`site_chrome.py` rewrites them. Only the labels, the addresses and the current page live here: the look is
site/chrome.css, the dropdown and the small-screen menu are site/chrome.js.
"""
import argparse
import html
import pathlib
import re
import sys

SITE = pathlib.Path(__file__).resolve().parents[2] / 'site'
LANGUAGES = ('en', 'fr', 'de', 'es')
REPOSITORY = 'https://github.com/Paullux/GalleonCore/'  # the guide's test only lets pages link to this project below this prefix


def t(en, fr, de, es):
    return dict(en=en, fr=fr, de=de, es=es)


# Top bar. `href` is relative to site/. A group has `children` and no address of its own.
NAV = [
    ('home', 'index.html', t('Home', 'Accueil', 'Startseite', 'Inicio')),
    ('install', 'install.html', t('Install', 'Installer', 'Installieren', 'Instalar')),
    ('news', 'news.html', t('What’s new', 'Nouveautés', 'Neuigkeiten', 'Novedades')),
    ('discover', None, t('Discover', 'Découvrir', 'Entdecken', 'Descubrir')),
    ('status', 'status.html', t('Status & tech', 'Statut & technique', 'Status & Technik', 'Estado y técnica')),
    ('about', 'about.html', t('About', 'À propos', 'Über uns', 'Acerca de')),
]
DISCOVER = [
    ('presentation', 'presentation.html', t('Presentation', 'Présentation', 'Präsentation', 'Presentación')),
    ('keys-fx', 'keys-fx.html', t('Keyboard effects', 'Effets de clavier', 'Tastatureffekte', 'Efectos de teclado')),
    ('themes', 'themes.html', t('Themes', 'Thèmes', 'Themen', 'Temas')),
    ('openrgb', 'openrgb.html', t('OpenRGB', 'OpenRGB', 'OpenRGB', 'OpenRGB')),
    ('key-signals', 'key-signals.html', t('The pipe', 'Le tuyau', 'Die Leitung', 'La tubería')),
    ('guide', 'guide.html', t('Guide', 'Guide', 'Anleitung', 'Guía')),
]
# Bottom dock, in the order the owner asked for. `None` as an address means an external link or a button.
LABEL = {key: label for key, _, label in DISCOVER}  # the dock reuses the labels of the Discover menu, found by key
DOCK = [
    ('source', REPOSITORY, t('Source code', 'Code source', 'Quellcode', 'Código fuente')),
    ('keys-fx', 'keys-fx.html', LABEL['keys-fx']),
    ('themes', 'themes.html', LABEL['themes']),
    ('openrgb', 'openrgb.html', LABEL['openrgb']),
    ('key-signals', 'key-signals.html', LABEL['key-signals']),
    ('guide', 'guide.html', LABEL['guide']),
    ('how-made', 'about.html#how-made', t('How it’s made', 'Comment c’est fait', 'So entsteht es', 'Cómo está hecho')),
    ('privacy', 'privacy.html', t('Privacy', 'Confidentialité', 'Datenschutz', 'Privacidad')),
    ('terms', 'terms.html', t('Terms of use', 'CGU', 'Nutzungsbedingungen', 'Condiciones de uso')),
]
PRIVACY_CHOICES = t('Privacy choices', 'Choix de confidentialité', 'Datenschutzeinstellungen', 'Opciones de privacidad')
DISCLAIMER = t(
    'GalleonCore is not affiliated with Corsair or Elgato. Corsair, Galleon and Stream Deck are trademarks of their respective owners.',
    'GalleonCore n\'est affilié ni à Corsair ni à Elgato. Corsair, Galleon et Stream Deck sont des marques de leurs propriétaires respectifs.',
    'GalleonCore steht in keiner Verbindung zu Corsair oder Elgato. Corsair, Galleon und Stream Deck sind Marken ihrer jeweiligen Inhaber.',
    'GalleonCore no está afiliado a Corsair ni a Elgato. Corsair, Galleon y Stream Deck son marcas de sus respectivos propietarios.')
CREDITS = t('Made by Paul Woisard and contributors.', 'Réalisé par Paul Woisard et les contributeurs.',
            'Entwickelt von Paul Woisard und Mitwirkenden.', 'Creado por Paul Woisard y colaboradores.')
LABELS = dict(
    site=t('Site', 'Site', 'Website', 'Sitio'),
    menu=t('Menu', 'Menu', 'Menü', 'Menú'),
    main=t('Main navigation', 'Navigation principale', 'Hauptnavigation', 'Navegación principal'),
    more=t('Discover: more pages', 'Découvrir : autres pages', 'Entdecken: weitere Seiten', 'Descubrir: más páginas'),
    github=t('GitHub (opens the source code)', 'GitHub (ouvre le code source)', 'GitHub (öffnet den Quellcode)', 'GitHub (abre el código fuente)'),
)
SELECT_OPTIONS = ('<option value="en">English</option><option value="fr">Français</option>'
                  '<option value="de">Deutsch</option><option value="es">Español</option>')
LANGUAGE_LABEL = 'Language / Langue / Sprache / Idioma'
# The home page's own script finds its selector by id, the other pages' by attribute: never both on one element.
SELECT = {
    'home': f'<select class="lang-toggle" id="lang-select" aria-label="{LANGUAGE_LABEL}">{SELECT_OPTIONS}</select>',
    'legal': f'<select class="lang-toggle" data-legal-lang-select aria-label="{LANGUAGE_LABEL}">{SELECT_OPTIONS}</select>',
}
EXTERNAL = ('<svg class="sc-ext" aria-hidden="true" viewBox="0 0 16 16" width="14" height="14" fill="none" stroke="currentColor" '
            'stroke-width="1.6" stroke-linecap="round" stroke-linejoin="round"><path d="M9 2h5v5M14 2 7.5 8.5M12 9.5V13a1 1 0 0 1-1 1H3a1 1 0 0 1-1-1V5a1 1 0 0 1 1-1h3.5"/></svg>')

HEADER_MARKS = ('<!-- chrome:header -->', '<!-- /chrome:header -->')
DOCK_MARKS = ('<!-- chrome:dock -->', '<!-- /chrome:dock -->')
CURRENT = ' aria-current="page"'


def esc(text):
    return html.escape(text, quote=True)


def spans(table):
    return ''.join(f'<span lang="{lang}">{esc(table[lang])}</span>' for lang in LANGUAGES)


def attr_table(name, table):
    """data-localized for an attribute: the page script switches it with the language."""
    return f'data-localized="{name}" ' + ' '.join(f'data-{lang}="{esc(table[lang])}"' for lang in LANGUAGES)


def aria(table):
    return f'aria-label="{esc(table["en"])}" ' + attr_table('aria-label', table)


def header(root, current_nav=None, current_page=None, select='legal', brand_id=False, brand_href=None):
    """The top bar. `current_nav` is a NAV key, `current_page` a DISCOVER key (both may be None)."""
    items = []
    for key, href, label in NAV:
        if key != 'discover':
            cur = CURRENT if key == current_nav else ''
            items.append(f'<a class="sc-link" href="{root}{href}"{cur}>{spans(label)}</a>')
            continue
        sub = ''.join(f'<a href="{root}{h}"{CURRENT if k == current_page else ""}>{spans(lb)}</a>' for k, h, lb in DISCOVER)
        cur = ' data-current="true"' if key == current_nav else ''
        items.append(
            f'<div class="sc-drop"{cur}><button type="button" class="sc-link sc-drop-button" aria-expanded="false" aria-haspopup="true" '
            f'{aria(LABELS["more"])}>{spans(label)}<svg aria-hidden="true" viewBox="0 0 10 6" width="10" height="6" fill="none" '
            f'stroke="currentColor" stroke-width="1.6" stroke-linecap="round" stroke-linejoin="round"><path d="m1 1 4 4 4-4"/></svg></button>'
            f'<div class="sc-menu">{sub}</div></div>')
    brand_attrs = f' href="{brand_href or root + "index.html"}"' + (' id="top"' if brand_id else '')
    return (f'{HEADER_MARKS[0]}\n<header class="site-bar"><div class="site-bar-in">\n'
            f'  <a class="sc-brand"{brand_attrs}><img src="{root}logo.svg" alt="" width="32" height="32">GalleonCore</a>\n'
            f'  <button type="button" class="sc-burger" aria-expanded="false" aria-controls="sc-nav">{spans(LABELS["menu"])}</button>\n'
            f'  <nav class="sc-nav" id="sc-nav" {aria(LABELS["main"])}>{"".join(items)}</nav>\n'
            f'  <div class="sc-tools"><a class="sc-github" href="{REPOSITORY}" {aria(LABELS["github"])}>GitHub{EXTERNAL}</a>\n'
            f'  {SELECT[select]}</div>\n'
            f'</div></header>\n{HEADER_MARKS[1]}\n')


def dock(root, current=None):
    """The fixed bottom tabs, the disclaimer and the credits. `current` is a DOCK key."""
    tabs = []
    for key, href, label in DOCK:
        target = href if href.startswith('https://') else root + href
        cur = CURRENT if key == current else ''
        tabs.append(f'<a href="{target}"{cur}>{spans(label)}</a>')
    tabs.append(f'<button type="button" data-open-privacy-choices>{spans(PRIVACY_CHOICES)}</button>')
    return (f'{DOCK_MARKS[0]}\n<footer class="site-dock">\n'
            f'  <nav class="dock-tabs" {aria(LABELS["site"])}>{"".join(tabs)}</nav>\n'
            f'  <p class="dock-note">{spans(DISCLAIMER)} {spans(CREDITS)}</p>\n'
            f'</footer>\n{DOCK_MARKS[1]}\n')


# The static pages: file -> (root, header arguments, dock key).
PAGES = {
    'index.html': dict(select='home', nav='home', page=None, dock=None, brand_id=True, brand_href='#top'),
    'install.html': dict(select='legal', nav='install', page=None, dock=None),
    'news.html': dict(select='legal', nav='news', page=None, dock=None),
    'presentation.html': dict(select='legal', nav='discover', page='presentation', dock=None),
    'status.html': dict(select='legal', nav='status', page=None, dock=None),
    'about.html': dict(select='legal', nav='about', page=None, dock='how-made'),
    'keys-fx.html': dict(select='legal', nav='discover', page='keys-fx', dock='keys-fx'),
    'themes.html': dict(select='legal', nav='discover', page='themes', dock='themes'),
    'theme-format.html': dict(select='legal', nav='discover', page='themes', dock='themes'),
    'openrgb.html': dict(select='legal', nav='discover', page='openrgb', dock='openrgb'),
    'key-signals.html': dict(select='legal', nav='discover', page='key-signals', dock='key-signals'),
    'privacy.html': dict(select='legal', nav=None, page=None, dock='privacy'),
    'terms.html': dict(select='legal', nav=None, page=None, dock='terms'),
}
LEGACY_HEADER = re.compile(r'[ \t]*<header class="(?:wrap site-head|legal-head)">.*?</header>[ \t]*\n', re.S)
LEGACY_FOOTER = re.compile(r'[ \t]*<footer class="(?:wrap site-foot|legal-links)">.*?</footer>[ \t]*\n', re.S)
MARKED = {name: re.compile(re.escape(a) + r'.*?' + re.escape(b) + r'\n', re.S) for name, (a, b) in
          (('header', HEADER_MARKS), ('dock', DOCK_MARKS))}
STYLE = '<link rel="stylesheet" href="chrome.css">\n<script src="chrome.js" defer></script>\n'


def replace_block(source, kind, new, legacy):
    marked = MARKED[kind]
    if marked.search(source):
        return marked.sub(lambda _m: new, source, count=1)
    if legacy.search(source):
        return legacy.sub(lambda _m: new, source, count=1)
    raise ValueError(f'no {kind} to replace')


def apply_to_page(name, source):
    spec = PAGES[name]
    new_header = header('', spec['nav'], spec['page'], spec['select'], spec.get('brand_id', False), spec.get('brand_href'))
    out = replace_block(source, 'header', new_header, LEGACY_HEADER)
    # A header left inside the old wrapper would not span the page: it sits right after <body>, before any wrapper.
    if name != 'index.html' and not re.search(r'<body[^>]*>\s*' + re.escape(HEADER_MARKS[0]), out):
        out = MARKED['header'].sub('', out, count=1)
        out = re.sub(r'(<body[^>]*>\n)', lambda m: m.group(1) + new_header, out, count=1)
    out = replace_block(out, 'dock', dock('', spec['dock']), LEGACY_FOOTER)
    if 'href="chrome.css"' not in out:
        out = out.replace('</head>', STYLE + '</head>', 1)
    return out


# Cloudflare Pages serves 404.html for any unknown address, at any depth (/a/b/c), so it can only use addresses from the root.
NOT_FOUND = 'site/404.html'


def apply_to_not_found(source):
    out = replace_block(source, 'header', header('/', None, None, 'legal'), LEGACY_HEADER)
    return replace_block(out, 'dock', dock('/', None), LEGACY_FOOTER)


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check', action='store_true', help='fail when a committed page differs')
    args = parser.parse_args(argv)
    stale = []
    for name in PAGES:
        path = SITE / name
        source = path.read_text(encoding='utf-8')
        out = apply_to_page(name, source)
        if out != source:
            stale.append(name)
            if not args.check:
                path.write_text(out, encoding='utf-8')
    not_found = SITE / '404.html'
    source = not_found.read_text(encoding='utf-8')
    out = apply_to_not_found(source)
    if out != source:
        stale.append('404.html')
        if not args.check:
            not_found.write_text(out, encoding='utf-8')
    if stale and args.check:
        print('out of date (run tools/website/site_chrome.py):', *stale, sep='\n  ', file=sys.stderr)
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main())
