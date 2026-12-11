# GalleonCore 1.0.0

GalleonCore 1.0.0 covers the Stream Deck module of the Corsair Galleon 100 SD and, new in this release, its RGB keyboard, on Linux and
on Windows. The exit checklist is [`RELEASE_1_0.md`](RELEASE_1_0.md); the history and design notes are in
[`ROADMAP.md`](../ROADMAP.md) (French).

## What's new since 0.3.0

- **Live keyboard lighting:** one colour, a moving rainbow or a sky that follows the hour of the day; keyboard brightness with a
  24 h curve; "lights off until morning" for the module, the dial rings and the keyboard; a colour for each dial ring. The lighting is
  off until you switch it on in Bosun, and nothing is ever written to the keyboard's own memory.
- **Keyboard effects (`*.keys-fx`):** create, edit, preview, import and export effects in Bosun, with fades and SVG textures; an
  effect can be chosen for each game, and the keys of a running game can be lit. The keyboard can follow the module's screensaver.
- **The keys glow under your fingers** (off by default, with a colour and a ripple style of your choice) and **key signals**: another
  program can light single keys through the session bus (Linux) or the local endpoint (Windows) with `galleon-key-signal`. It is off by
  default, declarative, bounded in time, and no key press is ever returned to the program.
- **Module and Bosun:** profiles (a complete pages file you choose, in the window and the tray menu), more key actions (F1 to F12,
  the arrows, seven media keys), a Dials tab, a Test button for each screensaver video, the module follows the theme tab open in
  Bosun, and a Keyboard tab with three modes (Legacy, GalleonCore, Custom effects).
- **Online guide:** a step-by-step guide in four languages at <https://galleoncore.xyz/guide>, with a Help button in Bosun that opens the
  page of the tab you are looking at in your browser.
- **Windows:** a recipe of acceptance tests (every required row passes on the maintainer's machine), a test-signed MSIX package for
  trial builds (not part of this release, see [`WINDOWS_MSIX.md`](WINDOWS_MSIX.md)), and the "Start with Windows" button for it.

## Installation and compatibility

Direct downloads: Windows Setup, DEB (Ubuntu 24.04 and 26.04), RPM (Fedora 43 and 44), Arch AUR and AppImage; the PPA and COPR provide
updates. Existing profiles and personal settings are not overwritten. The supported Qt baseline remains 6.4.

## Limits to know

- **The Windows Setup is not signed** (the signing request was declined): SmartScreen warns on first launch.
- Windows results come from **one machine** and one keyboard firmware; Linux results from the maintainer's hardware. Other keyboards,
  firmwares and setups may differ.
- The screensaver on the keyboard may end without any action of the person (seen on Linux with a sensitive mouse, under study: the system's idle time is
  reset without a known cause). The keyboard comes back as expected.
- Plasma widgets remain planned. The OpenRGB plugin is kept for documentation only.
- German and Spanish wording was prepared with AI assistance (Spanish was reviewed by a native speaker for issue 181); further review is
  welcome.

## Résumé en français

GalleonCore 1.0.0 apporte l'éclairage RVB du clavier : éclairage en direct (couleur, arc-en-ciel, ciel selon l'heure), luminosité et
courbe de 24 h, « éteint jusqu'au matin », effets de clavier `*.keys-fx` avec éditeur, un effet par jeu, touches qui s'allument sous les
doigts et signaux de touches pour d'autres programmes (désactivés par défaut, sans jamais renvoyer de frappe). S'y ajoutent les profils,
de nouvelles actions de touches, l'onglet Dials et un guide en ligne en quatre langues avec un bouton Aide dans Bosun. Le Setup Windows
n'est pas signé (SmartScreen avertit au premier lancement) et les résultats Windows viennent d'une seule machine.

[Full changelog](https://github.com/Paullux/GalleonCore/compare/v0.3.0...v1.0.0)
