<!--
SPDX-FileCopyrightText: 2026 Paul Woisard
SPDX-License-Identifier: GPL-3.0-or-later
-->

# Centre d'aide : relecture et mise en ligne (phase 5)

État au 9 décembre 2026. Plan d'origine : `docs/GUIDE_PLAN.md`. Le guide est publié mais **caché** : `noindex`, non lié
depuis les autres pages, absent de `sitemap.xml`. Adresse : `https://galleoncore.xyz/guide`.

## 1. Ce qui existe

| Parcours | Pages |
| --- | --- |
| A Bien démarrer | Découvrir GalleonCore, Installer, Premiers pas en 5 minutes, La fenêtre, Mises à jour |
| B Personnaliser le module | Un onglet de thème, Créer un thème, Choisir l'action d'une touche, Partager ou installer un thème, Fonds d'écran, Ajouter son fond d'écran |
| C Éclairage RGB | Clavier, Activer l'éclairage en direct, Utiliser et créer des effets de clavier |
| D Écrans et animations | Widgets, Organiser les widgets, Veille, Configurer une veille, Molettes |
| E Jeu et multimédia | Mode Jeu (aperçu), Mode Jeu : illustration et FPS, Logiciel d'enregistrement |
| F Dépannage | Problèmes courants, Signaler un problème sur GitHub |

Les sources sont dans `tools/website/guide/` (un fragment par page et par langue) ; `python3 tools/website/build_guide.py`
régénère `site/guide.html` et `site/guide/`.

## 2. Relecture de l'allemand et de l'espagnol (à faire par le propriétaire)

Ces deux langues sont rédigées par Claude. Les libellés de Bosun cités entre guillemets sont vérifiés par un test contre
`bosun/translations/*.json` : ce qui reste à relire, c'est la **prose** autour. Points d'attention :

- **Reiter / Tab (DE)** : le guide dit « Reiter » ; les traductions de Bosun mélangent « Reiter » (« Dieser Reiter ») et « Tab »
  (« Diesen Tab teilen »). À uniformiser des deux côtés si tu préfères l'un.
- **Tiempo real (ES)** : Bosun dit « iluminación en tiempo real » ; le guide suit Bosun.
- **Veille (FR) / Bildschirmschoner (DE) / Protector de pantalla (ES)** : noms d'onglet repris de Bosun.
- **Chemins de menu d'applications tierces** : celui d'OBS est repris des textes de Bosun (traduits) ; celui de l'application
  Elgato est donné en anglais dans les quatre langues, faute de pouvoir vérifier ses traductions.
- **Formules de politesse** : « vous » en français, « Sie » en allemand, « usted » en espagnol.
- Le fichier `tools/website/guide/pages/*.de.html` et `*.es.html` se relit comme du HTML simple ; pour corriger, éditer le
  fragment puis lancer le générateur (le test `test_build_guide` vérifie que les pages publiées correspondent aux sources).

## 3. Points à confirmer sur le matériel ou dans le code

Rédigés d'après le code sans validation sur le module (décision du 9 décembre : documenter sans prétendre valider) :

- import et export `.gctheme` et `.keys-fx` ; thèmes installés ;
- éclairage en direct, effets, lueur et onde sous les touches ; clavier qui suit la veille ; extinction jusqu'au matin ;
- Mode Jeu : FPS (PresentMon, MangoHud), illustration et choix à la molette de droite ; OBS ;
- démarrage avec Windows et installation Setup / ZIP (la voie MSIX n'est pas documentée) ;
- liste exacte des commandes du lecteur multimédia (reprise de la liste interne ; les libellés affichés peuvent différer) ;
- le conseil « débranchez puis rebranchez le module » est un conseil général, pas une procédure documentée dans le code.

Corrigé pendant cette phase : la touche qui mène à une page « plus » affiche **`NEXT >`** (et la seconde page se termine par
**`< BACK`**), d'après `BosunBackend::addSubPage` ; le guide disait « More ».

## 4. Validation faite

- `tools/test_build_guide.py` : pages publiées = sources ; quatre langues ; titres ; navigation précédent/suivant ; liens, ancres,
  images ; index de recherche ; anciennes ancres ; un seul `h1` par article et pas de niveau de titre sauté ; identifiants uniques ;
  étiquettes des champs ; tailles des images ; fenêtre d'agrandissement étiquetée dans les quatre langues.
- `tools/test_guide_page.py` : même nombre de sections par langue, images avec description, `noindex`, non lié, hors sitemap,
  aucune ressource externe (seuls des liens vers le dépôt GitHub du projet), **chaque libellé cité existe dans les traductions de
  Bosun de la langue de l'article**.
- Contrôles à la main dans Chromium : pages du guide en français et en allemand à 390 px (pas de défilement horizontal, pas
  d'erreur de console), recherche, redirection des anciennes ancres, agrandissement des captures.
- Aucun changement de `bosun/`, `daemon/` ni `lib/`.

Non fait : relecture avec un lecteur d'écran, mesure de contraste automatisée, captures des nouvelles pages (les tutoriels
n'ont pas de capture propre : seules les six captures de la première version sont utilisées ; en ajouter se fait avec
`galleon-bosun --screenshot`, jamais de fausse capture).

## 5. Décision de mise en ligne (propriétaire)

Quand tu veux rendre le guide public, il faut, dans une PR dédiée :

1. retirer `<meta name="robots" content="noindex">` dans `build_guide.py` (page `head`) et régénérer ;
2. ajouter les pages (au moins `guide.html`, de préférence aussi `guide/*/*.html`) à `site/sitemap.xml` ;
3. ajouter un lien vers `guide.html` depuis l'accueil et le pied de page des autres pages ;
4. adapter `tools/test_guide_page.py` (le test « non lié, hors sitemap, `noindex` » devient le test inverse) et vérifier
   `tools/test_site_under_construction.py` ;
5. fusionner : le workflow Pages publie aussitôt (`site/**`).

Rien de cela n'est fait tant que tu ne l'as pas décidé.
