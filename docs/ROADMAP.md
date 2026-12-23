# Feuille de route

Notes de conception du projet (en français). Le README public est en anglais.

## Langues de Bosun — 31 octobre 2026

`bosun::LanguageSettings` gère le choix système/en/fr/de/es et sa persistance
locale, séparément des profils. Un adaptateur `QTranslator` lit des catalogues
JSON intégrés à `bosun_core` ; aucun outil Linguist ni paquet de langue séparé
n’est requis à la compilation ou à l’installation. Le choix ne concerne que le
processus Bosun, pas la langue du démon ni les libellés personnels du module.
`main.cpp` relie le changement à la retraduction QML et au rafraîchissement du
menu de notification et des propriétés de présentation. Les messages conservés
par le panneau Updates restent sous forme de texte source jusqu’à leur affichage.
Aucune dépendance du démon vers Bosun n’est ajoutée. Les comptes rendus du helper
FPS conservent leur type d’élément pour traduire les suffixes d’affichage sans
modifier les noms ni les identifiants utilisés pour appliquer les réglages.
La barre d’onglets mesure les titres avec `FontMetrics` et délègue la répartition
pure des largeurs à `bosun/qml/TabWidths.js` : titre actif entier, diminution
égale des autres jusqu’au minimum, puis défilement. Une `Behavior on width`
QML anime les largeurs pendant une seconde (`InOutCubic`) ; le suivi de la
sélection utilise la géométrie réellement affichée à chaque étape. Le modèle
d’onglets ne dépend plus de la couleur du dernier thème, afin de ne pas recréer
les délégués et interrompre la transition. Les captures restent statiques.
Le sélecteur de langue reste
séparé de cette géométrie. Le calcul et le maintien en vue de la sélection sont
testés, y compris avec huit thèmes longs et les titres allemands.
Détails de maintenance et limites : [TRANSLATIONS.md](TRANSLATIONS.md).

## Mise à jour technique — 27 octobre 2026

La [PR #61](https://github.com/Paullux/GalleonCore/pull/61), issue des recherches d'[Aaryush1 dans l'issue #56](https://github.com/Paullux/GalleonCore/issues/56), documente **un flux de couleurs non persistantes par touche** sur le clavier Galleon 100 SD (**firmware de la partie clavier 2.3.88, Windows 11, une seule unité testée**). Cela remplace l'ancienne incertitude sur l'existence de ce flux, **mais GalleonCore ne fournit toujours pas de pilote RGB clavier natif**. Cette partie clavier est distincte du firmware du module Stream Deck, notamment le problème Windows observé en version **3.06.005**.

- Documentation de référence : [séquence, index LED, limites et journaux sans frappes](protocol/README.md#live-per-key-lighting-windows-2026-10-25). Distinguer observations matérielles, hypothèses et configurations non essayées.
- Session Bragi sur l'interface vendor HID, propriété d'exploitation 3 = **2** (host-controlled), ressource `0x0022` liée au tampon 0, trame **exactement 440 octets** (`12 00` + 146 triplets RGB), puis *unbind* et retour en mode **1** (self-operated).
- **Sécurité obligatoire avant tout pilote** : ne jamais écrire les modes **3 ou 5** (bootloader), ni les fichiers de profils persistants ; vérifier strictement les trames et la liste blanche des commandes. Un arrêt brutal peut laisser les touches dans le dernier état : gérer sortie, veille, reconnexions et **watchdog séparé** qui restitue le contrôle.
- **Coexistence** : abandonner les écritures dès qu'un autre contrôleur (Web Hub, etc.) prend la main. Évaluer conflits OpenRGB, Éclairage dynamique Windows, autres sessions et tests d'endurance prolongés avant toute intégration native C++.
- **Périmètre non vérifié** : autres firmwares/unités, écriture sous Linux/hidraw, cartographie complète de la bande lumineuse, coexistence avec tous les logiciels.
- Le contributeur teste d'abord son prototype C# dans la durée ; aucune conversion C++ n'est promise. L'**issue #56 reste ouverte jusqu'à un pilote complet et stable intégré et validé**.

La préparation **v0.2.3** est tenue dans [la feuille principale](../ROADMAP.md) : illustrations Gaming persistantes, configuration MangoHud par sélection, diagnostic du firmware Stream Deck et notifications système sont présents dans main. Les notes de version, le site et les métadonnées des paquets sont préparés ensemble ; validation complète et CI vertes conditionnent le tag.

Les passages historiques ci-dessous décrivent les hypothèses et choix **à leurs dates respectives**, certains ayant été dépassés par les mesures d'octobre.

## 1. Matériel

- Clavier mécanique full-size : le pavé numérique est remplacé par un module Stream Deck Elgato (12 touches LCD, écran, 2 molettes).
- Switches MLX Pulse, polling 8 kHz, barre d'ambiance RVB, molettes rétroéclairées, double USB-C avec passthrough.
- Deux périphériques USB distincts :
  - partie clavier : `1b1c:2b0c` (d'après une issue OpenDeck) ;
  - partie Stream Deck : `1b1c:2b18` (d'après galleon-deck).
- Résolution de l'écran du haut **à vérifier** : les sources se contredisent (1280×720 ou 720×180). Voir `docs/PROTOCOL.md` de galleon-deck.
- Officiellement, Elgato ne supporte pas la fonction Stream Deck sous Linux.

## 2. Existant communautaire

### Stream Deck : protocole connu ✅
- **galleon-deck** (Python, MIT) : https://github.com/NLMP-DDHS/galleon-deck
  - keep-alive (feature report) toutes les 500 ms pour passer en mode hôte ;
  - images **JPEG** poussées vers les touches et l'écran ;
  - lecture des rapports touches et molettes ;
  - frappe via un clavier virtuel **uinput** ;
  - repli sûr : sans keep-alive, le firmware revient en pavé numérique ;
  - limite KDE Wayland : pas d'accès à la fenêtre active (contournable par un script KWin).
- Le protocole vient de **node-elgato-stream-deck** (MIT), support du Galleon depuis la v7.5.0 : https://github.com/Julusian/node-elgato-stream-deck
- **opendeck-galleon** (Rust, plugin OpenDeck) : https://github.com/shanelord01/opendeck-galleon
- Issues ouvertes : OpenDeck #255 et #272, StreamController #562.

### RVB : flux expérimental documenté, pilote GalleonCore non disponible ⚠️ (état d'octobre 2026 ; depuis, le RVB est écrit dans ce dépôt, voir la section 3 et le `ROADMAP.md` racine)
- Protocole Corsair **« V2 » / Bragi**, sur l'interface USB 1 du clavier principal.
- Les requêtes en lecture sont sans danger.
- Une **écriture de couleur avec un mauvais format de buffer a gelé la frappe** jusqu'au débranchement (constat de galleon-deck). La séquence fonctionnelle validée ultérieurement sur Windows est documentée dans la section du 27 octobre ; ne pas généraliser ce résultat à Linux ni à d'autres firmwares.
- Aucune trace de support du Galleon dans OpenRGB à ce jour.

## 3. Contrôleur RVB pour OpenRGB

**Décision du 12 novembre 2026 : ce plan est abandonné.** Le RVB (anneaux des molettes, puis clavier par touche) est écrit dans ce dépôt avec notre propre code, sans reprise de code d'OpenRGB et sans fork : voir [ROADMAP.md, section 4, point 6](../ROADMAP.md). Le texte ci-dessous est conservé comme historique de l'étude du 16 au 18 octobre.

Historique : Développé dans un fork d'OpenRGB, pas dans ce dépôt. OpenRGB contient déjà `Controllers/CorsairPeripheralV2Controller/`. Ajouter un appareil revient à :
1. ajouter le PID dans `CorsairPeripheralV2Devices.h/.cpp` ;
2. déclarer le format d'envoi : `CORSAIR_V2_TYPE_SW_COLOUR_BLOCK`, `HW_COLOUR_BLOCK`, `SW_TRIPLETS` ou `HW_TRIPLETS` ;
3. ajouter la disposition (KeyboardLayoutManager, `CORSAIR_V2_KB_LAYOUT_ISO` pour l'AZERTY) ;
4. ajouter les zones annexes : barre d'ambiance, anneaux des molettes ;
5. enregistrer le détecteur.

Exemple de merge request du même type : https://gitlab.com/CalcProgrammer1/OpenRGB/-/merge_requests/2367

Le gel observé par galleon-deck vient très probablement d'un mauvais format de buffer, d'un mauvais nombre de LED ou d'un mauvais adressage.

### Démarche
1. Identifier le PID et l'interface (`lsusb -v`).
2. Interroger le clavier en **lecture seule** d'abord : firmware, série, layout.
3. **Capturer le trafic officiel** avec Corsair Web Hub (WebHID dans Chromium, avec règle udev) pendant que `usbmon` et Wireshark enregistrent.
4. Ajouter l'entrée dans la table des appareils et tester.
5. Mapper les LED une par une.
6. Proposer une merge request au GitLab d'OpenRGB.

### Sécurité
- Un gel n'est **pas une brique** : un débranchement suffit.
- **Ne jamais écrire en flash** (sauvegarde matérielle, mode persistant). Rester en mode logiciel.
- Garder un second clavier branché.

### Estimation
- Format V2 existant : 2 à 4 soirées.
- Variante de protocole : 1 à 3 semaines de soirées.

### Décision : pilote dans le plugin (16 octobre 2026)

Plutôt que d'attendre une version d'OpenRGB qui intègre le contrôleur, le pilote RVB est enregistré **à l'exécution par le plugin**, via l'API des plugins d'OpenRGB (API v5, branche `master` : `RegisterVirtualRGBController`, structure `RGBController_Setup` avec ses rappels `DeviceUpdateLEDs` / `DeviceUpdateMode`). Un OpenRGB standard suffit. Source : `OpenRGBPluginInterface.h` et `RGBControllerInterface.h` d'OpenRGB.

- À prouver d'abord, sans clavier : un plugin minimal qui enregistre un faux contrôleur de 12 LED.
- Les contrôleurs « virtuels » n'ont pas été conçus pour du matériel réel : aucun exemple connu. **Plan B : patcher OpenRGB.**
- Le code Corsair V2 d'OpenRGB n'est pas exposé aux plugins : une implémentation native devra respecter le protocole désormais documenté et ne devra pas écrire sur le clavier avant validation indépendante de ses garde-fous (GPL-2.0-or-later pour la reprise éventuelle du code OpenRGB).
- La proposition au cœur d'OpenRGB reste l'objectif à terme.
- Qui écrit sur le clavier (plugin ou `galleond`) reste à trancher.

### Luminosité du clavier : étude d'un curseur (8 novembre 2026)

**Étude seulement, rien n'est implémenté.** Le protocole est décrit dans [`docs/protocol/README.md`](protocol/README.md#keyboard-brightness-property-0xea-linux-2026-11-08) : propriété `0xEA`, de 0 à 1000 par pas de 200 (les curseurs du Web Hub), conservée après un débranchement. Mesuré sur **une unité, firmware 2.3.88** ; les six paliers et la lecture sont désormais confirmés identiques sous Linux et sous Windows (même clavier) — seul le test de persistance au débranchement n'a été refait que sous Linux.

Contraintes retenues pour un curseur :
- **L'écriture est durable** : lire la valeur avant, la mémoriser dans la configuration, la remettre à la sortie et au démarrage suivant si le processus a été tué. Écrire seulement quand le curseur s'arrête, pas à chaque cran. Une atténuation qui ne doit pas durer passe par le flux par touche (volatile), pas par `0xEA`.
- **Céder la place** au Web Hub et à tout autre contrôleur, comme le décrit la section du 27 octobre (réponse non demandée, ou mode différent de 2).
- **Bosun n'ouvre jamais le HID** : il garde la valeur à restaurer, un autre processus lit et écrit.

Découpage envisagé, une responsabilité par fichier, dans une bibliothèque du clavier **indépendante** de celle du Stream Deck (LGPL-3.0-or-later comme `lib/`, aucune dépendance dans un sens ni dans l'autre) :

| Fichier | Responsabilité |
|---|---|
| `BragiFrame` | construire les trames (lire, régler une propriété), fonctions pures |
| `BragiReply` | valider une réponse (longueur, statut, valeur), fonctions pures |
| `Brightness` | paliers 0 à 1000 et pourcentages, valeur invalide refusée, fonctions pures |
| `KeyboardLink` | lire, mémoriser, écrire, restaurer, céder la place, au-dessus d'un `Transport` (testé avec un faux transport) |

**Transport.** À vérifier avant d'écrire quoi que ce soit : `HidTransport` (hidapi, hidraw sous Linux, HID natif sous Windows) choisit l'interface par son numéro (`interfaceNumber`) ; l'interface fabricant du clavier est la numéro 1. S'il suffit, il n'y a pas de transport propre au clavier et aucun pendant Windows à écrire. Sinon : une implémentation par système derrière l'interface `Transport`, choisie dans CMake.

**Confirmé le 8 novembre 2026, en lecture.** La sonde `tools/keyboard-read-probe` (lecture seule, propriétés `0x13` et `0xEA`, logique testée avec un faux transport) lit à travers `galleon::HidTransport` sous Windows et reçoit des réponses de 128 octets identiques à Linux, firmware et luminosité conformes à `bragi-probe.ps1` (détail dans [`docs/protocol/README.md`](protocol/README.md#galleonhidtransport-keyboard-probe-confirmed-on-windows-2026-11-08)). `HidTransport` suffit donc en lecture sous Windows ; reste à vérifier la même chose en écriture avant de commencer `KeyboardLink`.

**Windows.** La version Windows compte autant d'utilisateurs que les paquets Linux. `tools/windows/bragi-probe.ps1` (port de `tools/linux/bragi-probe.c`, `ReadFile`/`WriteFile` natifs sur l'interface fabricant) a confirmé le 8 novembre 2026, sur le même clavier, que la propriété `0xEA` et les six paliers du curseur du Web Hub sont identiques à ce qui a été mesuré sous Linux (détail dans [`docs/protocol/README.md`](protocol/README.md#keyboard-brightness-property-0xea-confirmed-on-windows-2026-11-08)). Restent à faire sous Windows : le test de persistance au débranchement (non refait, jugé redondant — la valeur vit dans le clavier, pas dans le pilote) et les concurrents de l'anneau lumineux (Dynamic Lighting, OpenRGB) pour l'écriture à venir. Relire [`WINDOWS_HID_HISTORY.md`](WINDOWS_HID_HISTORY.md) avant de décider qui ouvre le clavier et quand.

**Ordre.** Cette note et la documentation du protocole (une PR) ; série de tests sous Windows, puis mise à jour de la documentation ; ensuite seulement l'implémentation, dans une autre PR.

### Règles de séparation : bibliothèque et démon du clavier (10 novembre 2026)

Avant d'écrire la moindre ligne de `KeyboardLink`, les deux points laissés ouverts ci-dessus (ligne 113 et ligne 139) sont tranchés.

**Bibliothèque.** Le découpage en fichiers du 8 novembre (`BragiFrame`, `BragiReply`, `Brightness`, `KeyboardLink`) devient une bibliothèque **à part**, pas des fichiers ajoutés à `lib/` tel qu'il existe aujourd'hui :
- Dossier `lib/keyboard/` (en-têtes publics sous `include/galleon/keyboard/`), même licence LGPL-3.0-or-later que `lib/`, cible CMake séparée (`galleon_keyboard`).
- Elle ne dépend que de `Transport`/`HidTransport` (génériques, déjà utilisés en lecture par `tools/keyboard-read-probe`). Elle ne dépend jamais de `Protocol.h` ni de `StreamDeck.h`, et `Protocol`/`StreamDeck` ne dépendent jamais d'elle. Les deux protocoles appartiennent à deux parties USB différentes du même produit (clavier `1b1c:2b0c` contre module Stream Deck `1b1c:2b18`) : rien ne les relie à part le transport générique.
- Testée avec `tests/FakeTransport.h`, comme `StreamDeck` ; aucun test ne doit construire les deux bibliothèques ensemble pour vérifier le comportement de l'une.

**Démon.** `galleond` reste **un seul processus**, qui tient les deux parties USB (règle d'instance unique inchangée), mais par un composant séparé :
- Nouveau composant (nom provisoire `KeyboardController`) dans `daemon/`, propriétaire de son propre `Transport` ouvert sur l'interface fabricant (`MI_01`) de la partie clavier. La politique de sécurité déjà décrite (lire avant d'écrire, mémoriser, restaurer, céder la place) reste entièrement dans `KeyboardLink` ; `KeyboardController` ne fait que la brancher au reste du démon (D-Bus, configuration), exactement comme `ScreenController` le fait pour `StreamDeck`.
- Ni `ScreenController`, `PagesController`, `TileRenderer` ni `MprisController` n'appellent `KeyboardController`, et l'inverse non plus. Câblage à part dans `Wiring.cpp`.
- Cette fonction (luminosité, propriété `0xEA`) reste dans GalleonCore / `galleond` : ce n'est pas le pilote RVB par touche, qui reste bloqué. Mise à jour du 12 novembre 2026 : ce pilote ne ira plus dans un fork d'OpenRGB (section 3, abandonnée) ; s'il est écrit, ce sera avec notre propre code dans ce dépôt, dans un composant `galleond` à part, sans écrire ni lire dans les composants Stream Deck, ni dans `KeyboardController` pour la luminosité sans décision explicite.

Répond aux deux points laissés ouverts les 16 octobre et 8 novembre : c'est `galleond` qui écrit, dans une bibliothèque et un composant propres au clavier, jamais mêlés à ceux du Stream Deck. **Règle, rien d'implémenté.**

### Amorce de `lib/keyboard/` (10 novembre 2026)

Première tranche de code, suivant la règle ci-dessus, pour un premier essai de curseur de luminosité :
- `lib/keyboard/` (cible CMake `galleon_keyboard`, LGPL-3.0-or-later) : `BragiFrame` (trames get/set, fonctions pures), `BragiReply` (analyse d'une réponse get — 4 octets de valeur — ou set — simple écho de statut —, pure), `Brightness` (plage 0-1000, conversions pourcentage, pure), `KeyboardLink` (`readBrightness`/`writeBrightness` au-dessus d'un `galleon::Transport`, même discipline anti-trame-périmée/anti-timeout que `tools/keyboard-read-probe`, mais code indépendant : aucun include de `Protocol.h`/`StreamDeck.h`). Aucun fichier de `Protocol`/`StreamDeck` n'a été touché.
- `writeBrightness` écrit puis relit systématiquement pour confirmer la valeur ; une valeur hors 0-1000 n'est jamais envoyée. Le statut de l'écho est conservé mais ne décide pas seul du succès (le même principe que `KeyboardReadProbe::readProperty`, qui garde un statut non nul sans échouer).
- **Hors scope, à faire avant tout branchement dans `galleond`** : mémoriser la valeur précédente pour la restaurer à la sortie ou après un plantage, et céder la place au Web Hub (détection de mode étranger). Rien de cela n'est improvisé ici.
- Testé avec `tests/test_keyboardlink.cpp` (`tests/FakeTransport.h`), sur le même modèle que `tests/test_keyboardreadprobe.cpp`. `tools/check.py full` (Docker) confirme : GCC et Clang+ASan/UBSan (51/51 tests chacun), fuzzing, clang-tidy, qmllint, `reuse lint` — tout vert.
- **Confirmé sur le module (10 novembre 2026, Windows)** : outil manuel `tools/keyboard-brightness` (option CMake `GALLEON_BUILD_KEYBOARD_BRIGHTNESS_TOOL`, hors build par défaut), au-dessus de `galleon::HidTransport` comme `keyboard-read-probe`. Lecture et **écriture réelles** faites par le propriétaire sur son clavier (firmware 2.3.88) : fonctionne. **Confirmé aussi sous Linux le 11 novembre 2026** (lecture, écriture 100 puis 1000, relecture identique à chaque fois). Toujours pas de mémorisation/restauration ni de cession de place — l'outil n'écrit que si on le lui demande explicitement en argument.
- **Branché dans `galleond` (12 novembre 2026, essayé par le propriétaire sur son clavier : fonctionne)** : `KeyboardController` (`daemon/`), au-dessus de `writeBrightness`, avec le curseur de l'onglet Clavier de Bosun. Choix pris : le contrôleur n'ouvre rien au démarrage et ne garde rien, il ouvre l'interface fabricant (`MI_01`, collection vérifiée : page d'usage 0xFF42, usage 1) pour une demande puis la ferme ; seuls les pas de 100 de 0 à 1000 sont acceptés ; une demande à la fois, la plus récente remplace celle en attente ; au moins 300 ms entre deux écritures ; écriture sur un fil à part (la boucle du module envoie le keep-alive). Pas de mémorisation ni de restauration à la sortie : la valeur est celle que l'utilisateur a choisie et le clavier la conserve. **Reste ouvert** : lire la valeur actuelle pour placer le curseur (le point d'accès local de Windows n'a pas de réponse), céder la place au Web Hub (aujourd'hui : le fermer d'abord), (les onze crans, de 0 à 100 %, ont été essayés progressivement par le propriétaire : tous fonctionnent, sur une unité, firmware 2.3.88). D-Bus `org.galleoncore.Keyboard.SetBrightness(int)` sur l'objet `/org/galleoncore/Keyboard` ; Windows : action `keyboard-brightness` du point d'accès local.

## 4. Écran du clavier et Plasmoids

Un Plasmoid ne peut pas s'afficher directement sur le Galleon, qui attend des JPEG envoyés en HID.

Approche retenue : **des composants QML purs (dans `widgets/`, sans PlasmaCore), partagés par deux hôtes** :
- `galleond` les rend hors écran (`QQuickRenderControl` ou `grabToImage()`), encode en JPEG et pousse le résultat au Galleon ;
- les mêmes QML sont repris par les Plasmoids de `plasmoid/` ;
- les deux communiquent par **D-Bus**.

Débit : quelques images par seconde. Pas d'animation à 60 fps.

## 5. Architecture et ordre de réalisation

```
libgalleon (C++/Qt)            protocole HID Stream Deck + rendu QML hors écran → JPEG
 ├── galleond + D-Bus           démon autonome
 ├── Plasmoids (KDE)            mêmes widgets QML sur le bureau
 └── plugin OpenRGB (prévu)     configuration, synchro thèmes ↔ RVB
Contrôleur RVB                  → merge request au cœur d'OpenRGB
```

1. libgalleon et galleond sous Linux.
2. Contrôleur RVB, puis merge request à OpenRGB.
3. Plasmoids.
4. Plugin OpenRGB, une fois le contrôleur RVB accepté.
5. Portage Windows.

Les fonctions Stream Deck sortent du périmètre d'OpenRGB (éclairage uniquement) : elles vont dans un plugin séparé, pas dans le cœur.

*Note du 23 décembre 2026 : cet ordre est historique. Depuis la décision du 12 novembre 2026, il n'y a plus de merge request à OpenRGB ; le RVB est écrit dans `galleond` et `lib/keyboard/`, et `openrgb-plugin/` reste une intégration séparée.*

## 6. Portage Windows

| Brique | Linux | Windows |
|---|---|---|
| Accès HID (hidapi) | ✓ | ✓ (collection « vendor ») |
| Rendu QML → JPEG | ✓ | ✓ |
| Plugin OpenRGB | .so | .dll |
| Frappe des touches | uinput | `SendInput` |
| Plasmoids | ✓ | ✗ (petite fenêtre Qt à la place) |
| IPC | D-Bus | socket local ou QtRemoteObjects |

Conflit possible avec Elgato Stream Deck et Corsair Web Hub, à fermer. Valeur ajoutée faible sous Windows : c'est un bonus.

## 7. Licences

- OpenRGB : GPL-2.0-or-later, combinable avec du GPLv3.
- Le contrôleur RVB versé au cœur d'OpenRGB : GPL-2.0-or-later.
- `lib/` : **LGPL-3.0-or-later**.
- Reste du dépôt : **GPL-3.0-or-later**.
- Dépendances compatibles : galleon-deck et node-elgato-stream-deck (MIT), hidapi, Qt (LGPLv3), frameworks KDE (LGPL).

## 8. Fonds d'écran

Le rendu de l'écran d'état (et éventuellement des touches) se compose en trois couches :

```
3. Tuiles / widgets QML     horloge, capteurs, lecture en cours…
2. Voile de lisibilité      dégradé ou assombrissement sous les tuiles
1. Fond                     image fixe ou courte vidéo, éventuellement étalée sur les 12 touches
```

- Le fond est décodé et mis à l'échelle **une seule fois**, puis mis en cache ; seules les tuiles qui changent sont redessinées.
- Les fonds générés doivent respecter le ratio de la cible et une **zone de sécurité** pour les tuiles.
- Une palette extraite du fond peut colorer les tuiles.
- Éviter les dégradés fins : le clavier reçoit du JPEG, qui les dégrade en blocs.
- Styles envisagés (générés par IA une fois les specs connues) : manga classique, manga cyberpunk, cyberpunk occidental, personnage de jeu vidéo original, portrait de personnage fictif, ambiance cinéma ou série.
- Fonds du projet : [`public/wallpaper/`](../public/wallpaper/), un dossier par style avec un `PROVENANCE.md` (outil, date, prompt de chaque image), sous CC-BY-SA-4.0. Format de travail : 16:9 au plus grand, sujet dans la bande horizontale centrale (doit survivre à un recadrage 4:1), tiers gauche plus calme pour les tuiles.
- Règles légales et de licence : voir [`ASSETS.md`](../ASSETS.md). En bref : les styles sont libres, pas les personnages, marques, personnes réelles ni extraits.

## 9. Géométrie du périphérique

Les dimensions ne sont pas écrites en dur : elles vivent dans [`data/devices/galleon-100-sd.json`](../data/devices/galleon-100-sd.json), lu par `galleond` et par l'appli de réglages. Les valeurs sont vides (`null`) tant qu'elles ne sont pas mesurées.

Le calcul des zones de découpe de la grille de touches est une fonction pure de `libgalleon` (`galleon/Layout.h`, testée dans `tests/test_layout.cpp`) : à partir de la taille des touches et des espaces entre elles, en millimètres, elle découpe le cadre choisi sur l'image en 12 rectangles. Les parties qui tombent dans les espaces sont perdues, ce qui rend l'image continue à l'œil, comme vue à travers une grille.

## 10. Application de réglages

Nom : **Galleon Bosun** (choisi le 19 octobre 2026 ; *Discover* est aussi la logithèque de KDE). Elle vit dans le dossier `bosun/` du même dépôt, pas dans une branche séparée ; les décisions et le plan des onglets sont dans [ROADMAP.md](../ROADMAP.md) (§4).

- **Elle n'ouvre jamais le périphérique** : un seul processus peut tenir le clavier (keep-alive), c'est `galleond`. Bosun lit et modifie `pages.json` (validé par le même analyseur, écrit de façon atomique), dessine les touches avec le même code que le démon et se contente de lier `galleond_core` (donc `libgalleon` pour les constantes du protocole) ; elle n'utilise ni `Transport`, ni `HidTransport`, ni `StreamDeck`. Ce qui doit agir sur le matériel passe par D-Bus (`org.galleoncore.Deck`).
- Technologie : QML (Qt Quick) avec un petit module C++ (`bosun_core`), testé hors écran (`tests/test_bosun.cpp`).

### Import et recadrage d'images
1. Import par glisser-déposer ou sélecteur de fichiers KDE (PNG, JPEG, WebP), décodage avec une limite mémoire (`QImageReader::setAllocationLimit`), puisque le fichier est une donnée externe.
2. Recadrage par cible (écran d'état, grille des 12 touches, tuile Plasmoid) : cadre verrouillé au ratio de la cible, modes remplir/ajuster/rogner, grille des touches avec leurs espaces, zone de sécurité, indicateur de lisibilité.
3. Bouton « Essayer sur le clavier » : aperçu immédiat via `galleond`, sans enregistrer.
4. Enregistrement **non destructif** dans `~/.local/share/galleoncore/backgrounds/<nom>/` : image originale, `manifest.json` (rectangles de recadrage, origine, licence) et images pré-calculées par cible. Si la géométrie change, on régénère depuis les originaux.

### Fonds animés
- Sélection d'une plage dans une vidéo plus longue : fenêtre de **5 s par défaut**, déplaçable, aux bords extensibles (limites fixées par la mesure du débit).
- Même recadrage que pour les images, boucle fondue en option, pas de son.
- Extraction **une fois pour toutes** à l'enregistrement : recadrage, mise à l'échelle et encodage JPEG de chaque frame à la résolution exacte. `galleond` n'envoie ensuite que des JPEG prêts.
- **FFmpeg appelé en processus séparé** : isole les décodeurs vidéo (surface d'attaque) et évite toute question de licence de liaison.
- Ordre de grandeur : 5 s à 12 images/s = 60 JPEG, quelques Mo par clip.
- Lecture en pause quand la session est verrouillée ou en veille.
- La vidéo est réaliste sur l'écran d'état ; sur les 12 touches (12 JPEG par frame), elle dépendra du débit mesuré.

## 11. Robustesse

### Données externes
Toute donnée externe est non fiable jusqu'à sa validation complète : rapports HID du clavier, images et vidéos importées, fichiers de configuration. On valide dans l'ordre la longueur, les valeurs (identifiant de rapport, index de touche, crans de molette), puis la séquence. Une entrée invalide est rejetée et journalisée, jamais une cause de plantage. Les tests de cas limites (rapports tronqués, mauvais identifiant, index hors bornes) seront écrits à partir des premières captures réelles, pas avant.

### Fuites mémoire
- Les tests tournent sous ASan, UBSan et **LeakSanitizer**, activé explicitement ; le fuzzing détecte aussi les fuites.
- Angle mort : LSan ne voit que la mémoire devenue inaccessible à la sortie. Le vrai risque pour `galleond`, qui tourne des jours, est une **fuite logique** : un cache de frames ou des QObject qui s'accumulent en restant atteignables.
- À prévoir quand le démon affichera réellement des images : un **test d'endurance** qui le fait tourner plusieurs heures (changements de fond, vidéos en boucle, débranchements/rebranchements) en surveillant sa mémoire avec heaptrack ou valgrind/massif. Critère : la mémoire se stabilise au lieu de croître.

### Tests d'endurance CI — piste future

**Statut : proposition à étudier, non planifiée.** Aucun développement ni changement de conditions de publication n'est demandé à ce stade.

- **Test court avant une release (10 à 15 min, à évaluer)** : exécuter sur les runners GitHub Actions Ubuntu et Windows existants un scénario reproductible qui répète les ouvertures/fermetures de transport HID, pertes de lecture, échecs de keep-alive, reconnexions, rafales de touches/molettes, rechargements de pages, rendus et mise en veille simulée. Utiliser `tests/FakeTransport.h` et le faux backend de `test_hidtransport`, sans accès USB réel.
- **Démon complet, si réalisable** : prévoir un mécanisme d'injection d'un transport simulé dans `galleond` en mode de test afin d'exercer sa boucle d'événements et ses contrôleurs, pas seulement `StreamDeck` ou `HidTransport`. Ne pas rendre ce mode accessible par erreur dans une installation normale.
- **Observabilité et critères** : échec du job en cas de crash, retour inattendu, blocage/timeout ou comportement incorrect après reconnexion ; conserver les journaux de diagnostic utiles sans rapport HID brut ni données sensibles. Mesurer l'évolution de RSS / heap pour repérer une croissance persistante, avec seuils choisis après établissement d'une référence et sans confondre caches chauds et fuite.
- **Endurance nocturne facultative (~1 h)** : réitérer les scénarios à plus forte durée et surveiller la mémoire ; ce job pourrait rester non bloquant pour éviter de ralentir chaque PR ou release.
- **Condition de publication éventuelle** : n'ajouter le test court aux dépendances du workflow `.github/workflows/linux-release.yml` qu'après stabilisation du test, maîtrise du temps d'exécution et élimination des échecs intermittents ; conserver les validations actuelles (GCC/Clang, sanitizers, Windows et paquets Linux).
- **Limites** : les runners GitHub ne reproduisent pas les coupures électriques USB, le firmware Corsair, les conflits OpenRGB/éclairage dynamique, les performances réelles ni les réveils matériels. Les vérifications sur clavier physique restent complémentaires et nécessaires.

## 12. Liste de la réception du clavier

**Avant de brancher**
- [ ] Préparer Wireshark avec `usbmon` (`sudo modprobe usbmon`), garder un second clavier branché

**Identification**
- [ ] Brancher sans rien lancer, observer le mode pavé numérique natif
- [ ] `lsusb -v` et `usbhid-dump` sur `1b1c:2b0c` et `1b1c:2b18`, résultats dans `docs/protocol/`

**Mesures physiques, à la règle** (pour `data/devices/galleon-100-sd.json`)
- [ ] Taille d'une touche LCD et espace entre deux touches, horizontal et vertical
- [ ] Disposition des 12 touches (colonnes × rangées)
- [ ] Taille visible de l'écran d'état

**Stream Deck**
- [ ] Installer galleon-deck pour valider que le module répond sous Linux
- [ ] Lire son `docs/PROTOCOL.md`, confirmer la résolution de l'écran et des touches
- [ ] Mesurer le débit : images par seconde sur l'écran d'état, puis sur les 12 touches

**RVB, prudemment**
- [ ] Ouvrir Corsair Web Hub dans Chromium, changer quelques couleurs, capturer le trafic
- [ ] Lecture seule de notre côté : aucune écriture tant que le format n'est pas compris

**Ensuite, dans GalleonCore**
- [ ] Remplir `data/devices/galleon-100-sd.json` avec les mesures
- [ ] Implémenter le keep-alive et l'envoi d'une première image dans `libgalleon`, avec des tests construits sur les captures

## 9. Prochaines étapes (notes du 18 octobre 2026)

Fait : fond d'écran avec l'heure sur l'écran du Galleon, validé sur le matériel (`galleond --wallpaper …`, `--preview`).

À faire, dans cet ordre :
1. ~~**Touches et molettes**~~ **fait le 19 octobre** (appuis, rotations et images de touches validés sur le matériel) : analyser les rapports d'entrée (`01 00 0c 00` + 12 octets pour les touches, `01 03 03 00 …` pour les molettes, d'après galleon-deck) et émettre les signaux de `StreamDeck`. Puis envoyer des **images de touches** (rapports `02 07`, pas encore essayés sur le module).
2. **Pages de boutons et menus** : chaque touche a une icône et une action ; une touche peut ouvrir une page (menu). Exemples voulus : Discord, lecteur de musique (sous Linux via MPRIS), Ableton (surtout côté Windows), raccourcis clavier via uinput. Les actions et les pages sont décrites dans un fichier de configuration validé comme toute donnée externe.
3. **Écran de veille animé** : fond animé extrait en JPEG une fois pour toutes (voir §8, « Fonds animés »). Piste : une image générée animée avec le modèle `prunaai/p-video`. À vérifier avant : conditions d'utilisation et licence du modèle et du service, aucune œuvre, marque ou personne réelle (`ASSETS.md`), provenance consignée dans un `PROVENANCE.md`.
4. Service systemd utilisateur pour lancer `galleond` à la connexion.

Les icônes affichées par les touches en mode hôte viennent de la mémoire du module, pas de `galleond` : elles seront remplacées par celles des pages de boutons.

### Contrôle de la musique : Linux (MPRIS) et Windows (SMTC)

Source : le dépôt de l'utilisateur, https://github.com/Bit-Scripts/MusicLocal-Discord-Presence (MIT, Python ; `backends/mpris.py` et `backends/smtc.py` lus le 19 octobre 2026). Seuls des faits d'API sont retenus, aucun code n'est copié.

- **Linux, MPRIS** (`org.mpris.MediaPlayer2.*`, objet `/org/mpris/MediaPlayer2`) : état, `Metadata` (`xesam:title`, `xesam:artist` = liste, `mpris:artUrl` = `file://` ou `http(s)://`, `mpris:length` en microsecondes) et `Position` en microsecondes. C'est déjà ce que `MprisController` utilise (état, commandes) ; le projet source choisit simplement le premier lecteur trouvé, alors que `MprisController` préfère celui qui joue.
- **Windows, SMTC** (`GlobalSystemMediaTransportControlsSessionManager`) : la session « courante » du système (`get_current_session`) donne titre, artiste, miniature (flux à lire), `source_app_user_model_id` et la chronologie (position, fin). Les commandes existent dans l'API (lecture/pause, suivant, précédent, arrêt, changement de position) mais **pas le volume** : sous Windows le volume doit passer par l'audio du système (Core Audio), pas par SMTC.
- VLC : le projet source passe par l'API HTTP de VLC. Sous Linux, VLC expose MPRIS : ce détour n'est pas nécessaire.

Conséquence pour l'architecture : l'interface `MediaController` reste la frontière. Une classe `SmtcController` (C++/WinRT) s'y ajoutera pendant la phase Windows ; les pages de boutons n'ont rien à changer. À ajouter ensuite à l'interface : les **métadonnées** (titre, artiste, pochette, position, durée) pour un widget « en cours de lecture » sur l'écran du haut.
