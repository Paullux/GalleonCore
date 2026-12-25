<!--
SPDX-FileCopyrightText: 2026 Paul Woisard
SPDX-License-Identifier: GPL-3.0-or-later
-->

# Dials tab: actions without a press (design mockup)

Design reference for the "Actions sans appui" section planned for the Dials tab of Bosun (left dial: system volume, right dial: brightness). It is a **picture of an idea**, not of working software: nothing in it is implemented, and the numbers, wording and layout may change. The decisions and the order of the work are in `ROADMAP.md` (French).

![Mockup of the section: two columns, an interactive module simulator below](dials-actions-mockup.png)

## What the mockup fixes

- Left dial: a "system volume" checkbox. Right dial: three independent checkboxes (main monitor through DDC/CI, module, RGB part), each with the current level on the right.
- At the first notch of the right dial the selected targets align on their lowest level; then the common level moves by steps of 10 points.
- Two simulation-only checkboxes (monitor without DDC/CI, 24-hour RGB curve active) to test the unavailable cases without hardware.
- Placement: **above** the existing ring settings of the tab, as in the mockup (decided by the owner on 25 December 2026, after first saying below).

## Provenance (as `ASSETS.md` asks)

- Tool: ChatGPT, an HTML, CSS and JavaScript page rendered and captured on 25 December 2026.
- Prompt: supplied by the owner, kept below word for word (it is in French). It names no existing work, character or artist, and its only reference is the public screenshot of the Dials tab of this project.
- Review: the picture shows only this project's own interface; no character, trademark or real person.
- License: CC-BY-SA-4.0 (see the `.license` file next to the picture).

<details>
<summary>The prompt</summary>

```text
Génère une maquette graphique interactive haute fidélité en HTML, CSS et JavaScript de l'onglet « Molettes » de Galleon Bosun.
Utilise cette capture d'écran comme référence graphique :
https://galleoncore.xyz/screenshots/guide/dials.png
Reproduis fidèlement l'apparence de cette application de bureau Qt/QML, en conservant ses couleurs, sa typographie, ses onglets horizontaux, ses espacements et sa barre d'état inférieure.
Palette graphique :

* Arrière-plan principal : #1B1C1E.
* Barre de titre : #232528.
* Boutons : #303338.
* Contrôles actifs : #2D7B32.
* Texte principal : #F1F3F5.
* Texte secondaire : #A0A5AC.
* Séparateurs : #3D4044.
* Soulignement de l'onglet Molettes : #FFBE50.

Ajouter une section « Actions sans appui », organisée en deux colonnes séparées par une fine ligne verticale.
Dans la colonne gauche :

* Titre « Molette gauche : volume ».
* Case à cocher « Régler le volume du système ».
* Description du contrôle de la sortie audio par défaut.
* Information sur l'affichage temporaire du volume sur l'écran LCD.

Dans la colonne droite :

* Titre « Molette droite : luminosité ».
* Trois cases à cocher indépendantes :
   * Régler la luminosité de l'écran principal.
   * Régler la luminosité du module.
   * Régler la luminosité de la partie RGB.
* Afficher à droite de chaque case le niveau de luminosité actuel.
* Ajouter sous chaque case une courte description.
* Indiquer les conditions d'indisponibilité liées au DDC/CI et à la courbe de luminosité RGB sur 24 heures.

Sous ces deux colonnes, créer un simulateur interactif du module physique avec :

* À gauche, une molette circulaire métallique entourée d'un anneau lumineux vert.
* Au centre, un écran LCD rectangulaire noir affichant le volume ou la luminosité en pourcentage, avec une jauge horizontale orange.
* À droite, une molette circulaire métallique entourée d'un anneau lumineux blanc.
* Deux boutons « − » et « + » sous chaque molette pour simuler sa rotation.

Initialiser le volume à 45 %, le moniteur à 80 %, le module à 50 % et le clavier RGB à 20 %.
Lors du premier mouvement de la molette droite, synchroniser les périphériques sélectionnés sur leur valeur de luminosité la plus faible. Les mouvements suivants modifient cette valeur commune par pas de 10 points.
Ajouter deux cases réservées à la simulation permettant de tester l'absence de compatibilité DDC/CI et l'activation de la courbe RGB sur 24 heures.
Conserver sous cette nouvelle section les réglages existants des anneaux lumineux.
L'ensemble doit évoquer une véritable application de bureau native sous Linux ou Windows. Éviter les dégradés décoratifs, les effets de verre, les grandes cartes arrondies et l'esthétique des tableaux de bord web modernes.
Le résultat doit être sobre, compact, fonctionnel et visuellement cohérent avec Galleon Bosun.
```

</details>
