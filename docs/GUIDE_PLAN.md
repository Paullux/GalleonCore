<!--
SPDX-FileCopyrightText: 2026 Paul Woisard
SPDX-License-Identifier: GPL-3.0-or-later
-->

# Plan du centre d'aide (guide en ligne) : phase 1, audit et architecture

Statut : proposition, rien n'est publié. Le guide reste caché (noindex, non lié,
absent de `sitemap.xml`) jusqu'à décision du propriétaire.

## 1. Décisions déjà prises

1. Générateur Python en bibliothèque standard (`tools/website/build_guide.py`) à
   partir de fragments par page et par langue ; la sortie HTML est versionnée et un
   test vérifie qu'elle est identique à ce que produit le générateur.
2. DE et ES rédigés par Claude, signalés « à relire » dans les descriptions de PR.
3. Fusion phase par phase, le guide restant caché.
4. On documente les fonctions implémentées, y compris celles pas encore vues sur
   le matériel, sans prétendre à une validation matérielle.

## 2. Audit de l'existant

### 2.1 Site
- HTML statique écrit à la main. Les quatre langues cohabitent dans la même page :
  un `<article lang="en|fr|de|es">` par langue, masqué par `legal.css`
  (`:root[data-lang=…]`), sélecteur `data-legal-lang-select`, choix mémorisé dans
  `localStorage` (`galleoncore-lang`) par `privacy-consent.js`.
- `site/guide.html` : 186 lignes, 8 sections par langue (Window, Theme tabs,
  Keyboard, Wallpapers, Widgets, Gaming, Screensavers, Dials), six captures
  1240×740 dans `site/screenshots/guide/`. Ancres suffixées par la langue
  (`#window-en`).
- `tools/test_guide_page.py` impose : parité des sections entre langues, liens du
  sommaire valides, images avec `alt` > 10 caractères, guide non lié, absent du
  sitemap, `noindex`.
- Déploiement : `pages.yml` publie à chaque push sur `main` touchant `site/**` ou
  `tools/website/*`. Fusionner = publier ; les CI Linux/Windows ignorent `site/**`.
- Documents de format déjà publiés : `keys-fx.html`, `theme-format.html`, exemples
  `site/effects/*.keys-fx`, `site/themes/*.gctheme`.
- Aucune recherche, aucun menu latéral, aucun fil d'Ariane, aucune pagination.
  Une seule page longue.

### 2.2 Logiciel (source de vérité : le code)
Libellés relevés dans `bosun/translations/fr.json` (1017 entrées) et les QML.

- Onglets fixes de Bosun : **Clavier**, **Fonds d'écran**, **Widgets**, **Mode Jeu**
  (EN « Gaming »), **Veille** (EN « Screensavers »), **Molettes** (EN « Dials »),
  précédés des onglets de thème et du « + ».
- Onglet Clavier : trois modes, **Mode Corsair (Legacy)**, **Mode GalleonCore**,
  **Effets personnalisés** ; panneau d'effets, éditeur, aperçu (miniature),
  import/export `.keys-fx`, suivi de la veille, mode nuit (« Éteint jusqu'au
  matin »), images par seconde (~20 max, écran et touches compris).
- Onglet d'un thème (`TabEditor`) : nom, couleur, déplacement, suppression, page
  « plus » (12 touches de plus), fond d'écran de l'onglet (jusqu'à 4), partage en
  `.gctheme` (auteur, licence, description, réglages des molettes), import via
  `ThemeIncoming` (« Installer ce thème ? », ajouté comme nouvel onglet, rien
  n'est remplacé).
- Fonds d'écran : image affichée sur l'écran du module quand aucun morceau ne
  joue ; ajout d'une image personnelle avec cadrage (720×384).
- Widgets (720×384) : Horloge et date, Météo (Open-Meteo, coordonnées envoyées
  toutes les 15 min), CPU, RAM, Température CPU (Linux seulement via hwmon),
  Téléchargements, FPS du jeu (CSV MangoHud sous Linux, PresentMon sous Windows).
  Bouton Appliquer, rétablir la disposition par défaut.
- Veille : vidéos, ajout tel quel ou recadrage FFmpeg aux dimensions du module,
  titre, test, délai de démarrage, images par seconde, retrait.
- Mode Jeu : détection du jeu, pochette, FPS, configuration OBS / enregistrement,
  assistant FPS Linux (voir 2.3, point 3).
- Molettes : anneaux, comportement des deux molettes (pression, rotation).
- Mises à jour : panneau « Mises à jour de GalleonCore », vérification par GitHub
  (désactivable), notes de version.
- Démarrage avec Windows (Run HKCU ; MSIX : tâche de démarrage Windows).

### 2.3 Écarts et incohérences relevés
1. Le guide FR/DE/ES utilise les noms **anglais** des onglets (« Screensavers »,
   « Dials », « Gaming ») alors que Bosun FR affiche Veille, Molettes, Mode Jeu.
   À corriger : citer le libellé exact de la langue concernée.
2. Le guide ne couvre pas : installation par système, premiers pas, RGB (trois
   modes), effets personnalisés, import/export de thèmes côté interface, mode nuit,
   suivi de la veille par le clavier, mises à jour, dépannage.
3. Les clés de traduction de Bosun sont du **français** pour GamingPage,
   GameModePage et FpsSetupDialog (le reste est en anglais). Les traductions
   existent bien en en/de/es (vérifié sur « Configurer OBS », « Logiciel
   d'enregistrement », etc.) : ce n'est pas un bug visible, seulement une
   hétérogénéité des msgid. Impact pour le guide : le test de libellés doit
   chercher le texte **traduit**, pas la clé.
4. La température CPU n'existe pas sous Windows ; le guide ne doit pas la promettre.
5. Le guide actuel ne précise pas que sur KDE Wayland aucun temps d'inactivité
   n'est disponible (le clavier ne retarde pas la veille).
6. Plusieurs fonctions récentes (aperçu d'effet dans la miniature, miniature qui
   suit la page du module, report de la veille par le clavier, MSIX) ne sont pas
   encore vues sur le matériel : à documenter sans mention de validation.

### 2.4 Différences Linux / Windows à signaler dans le guide
Installation (paquets DEB/RPM/AUR, Setup NSIS, ZIP, MSIX) ; IPC (D-Bus contre
canal local par utilisateur) ; démarrage automatique ; FPS (MangoHud contre
PresentMon) ; capture/enregistrement (OBS sous Linux, Game Bar sous Windows) ;
température CPU ; ancrage de l'anneau des molettes (Windows Dynamic Lighting et
OpenRGB, concurrents non résolus) ; inactivité système (absente sous KDE Wayland).

## 3. Architecture proposée

### 3.1 Arborescence
```
site/guide.html                 hub (URL conservée), catégories A à F, recherche
site/guide/<parcours>/<page>.html
site/guide/guide.css, guide.js  amélioration progressive, sans framework
site/guide/search-index.json    index local (aucun service externe)
```
- Les anciennes ancres `#window-en`, `#keyboard-fr`… sont conservées : un petit
  script du hub redirige vers la page correspondante.
- Chaque page contient les quatre langues (même mécanisme `lang` + `data-lang`),
  donc pas de changement du système de traduction ni de `privacy-consent.js`.

### 3.2 Parcours
- **A Bien démarrer** : à quoi sert GalleonCore, installation Linux / Windows,
  premiers pas en 5 minutes, découvrir Bosun, mises à jour.
- **B Personnaliser le module** : thèmes, touches et actions, images, pages
  supplémentaires, import/export `.gctheme`, fonds d'écran (tutoriel complet).
- **C Éclairage RGB** : les trois modes, effets personnalisés (sélection,
  paramètres, éditeur, aperçu, sauvegarde, import/export `.keys-fx`, d'après
  l'implémentation réelle : `docs/KEYS_FX.md`, `site/keys-fx.html`).
- **D Écrans et animations** : widgets, économiseurs, suivi par le clavier, images
  par seconde, mode nuit, anneaux des molettes.
- **E Jeu et multimédia** : détection du jeu, pochette, FPS/CPU/GPU, OBS (Linux),
  Game Bar (Windows), commandes multimédia.
- **F Dépannage** : symptôme, causes probables, vérifications, procédure,
  comment signaler sur GitHub ; aucune commande dangereuse.

### 3.3 Modèle de tutoriel
Objectif, Prérequis, Étapes, Résultat attendu, En cas de problème, Pour aller plus
loin. Encadrés : Astuce, Attention, Important, Spécifique Linux, Spécifique
Windows.

### 3.4 Générateur
`tools/website/build_guide.py` lit `tools/website/guide/<parcours>/<page>.<lang>.html`
(fragments) et `guide.json` (arbre, titres, ordre). Sortie : pages complètes avec
navigation latérale, menu mobile, fil d'Ariane, sommaire, précédent/suivant,
`search-index.json`. Sortie versionnée ; un test régénère en mémoire et compare.
Python stdlib uniquement.

### 3.5 Interface
Accueil par catégories, navigation latérale repliable, menu mobile, recherche
locale (JSON, filtrage côté client), captures agrandissables (`<dialog>`),
navigation clavier et lecteur d'écran, `prefers-reduced-motion`, contraste AA,
pas de suivi, pas de ressource externe.

### 3.6 Captures et vidéos
Captures réelles uniquement (Bosun `--screenshot` hors écran), optimisées, avec
`alt` ; si une capture n'est pas réalisable (matériel), un emplacement documenté
dans un fichier de suivi `docs/GUIDE_SCREENSHOTS.md`, jamais de fausse capture.

## 4. Tests prévus
- Parité des sections et des pages entre EN/FR/DE/ES.
- Liens internes et ancres valides ; anciennes ancres redirigées.
- Images : existence, dimensions, `alt` > 10 caractères.
- **Libellés d'interface cités** (entre « » ou `<kbd>`/`<span class="ui">`) :
  présents dans `bosun/translations/<lang>.json` de la langue de l'article.
- Le guide reste noindex, non lié depuis les autres pages, absent du sitemap.
- Sortie du générateur identique au fichier versionné.
- Les tests existants (`test_guide_page.py`, `test_site_under_construction.py`)
  sont adaptés, pas affaiblis.
- Aucun changement dans `bosun/` ni `daemon/`.

## 5. Phasage (une PR par phase)
1. Cette phase : audit et plan (`docs/GUIDE_PLAN.md`), aucun changement du site.
2. Générateur, composants (navigation, menu, recherche, encadrés, visionneuse),
   migration du contenu actuel sans perte, tests de structure.
3. Parcours A et tutoriels essentiels de B.
4. Documentation avancée : C (RGB), D, E, F.
5. i18n complète, relecture DE/ES, validation finale (écrans, accessibilité,
   liens), corrections ; décision du propriétaire pour la mise en ligne
   (retrait de noindex, lien depuis l'accueil, sitemap).

## 6. Risques
- Fusionner `site/**` publie aussitôt : garde-fou = noindex + pas de lien.
- Volume de texte en quatre langues : DE/ES brouillon, relecture nécessaire.
- Captures de fonctions non vues sur le matériel : on documente le logiciel
  (aperçu hors écran) sans parler du module physique.
