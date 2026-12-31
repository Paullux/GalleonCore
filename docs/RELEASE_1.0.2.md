# GalleonCore 1.0.2

A release about the two dials of the Stream Deck module, with the level shown on the module's screen, and two fixes. Nothing in your
settings changes unless you choose it: the right dial keeps seeking in the media until you pick brightness in Bosun.

## What's new since 1.0.1

- **Left dial: the volume.** Turning it changes the volume and the module's screen shows "Volume NN %" for a moment. On Windows it is
  the system volume. On Linux it is the volume of the media player when one is open, and the system volume when none is open. A
  "volume" box in the Dials tab of Bosun turns this off.
- **Right dial: the media or a brightness, never both.** Bosun's Dials tab has two modes. "Seek in the media" is the behaviour you had.
  "Change the brightness" moves one level shared by the targets you tick: the module's screen, the colours of the keyboard lighting
  (direct lighting) and the main screen. With no target ticked the dial does nothing. The screen names the level in Bosun's language.
- **The main screen's brightness** follows the right dial on Windows (the system's monitor configuration, over DDC/CI) and on KDE
  Plasma 6 (its own brightness service). Other desktops are not supported yet and Bosun says so in the Dials tab. A screen that does
  not answer is left alone and nothing is written to it.
- **Animated sky:** it no longer restarts when another file of the folder changes. The fix comes from Aaryush1 (#325, taken over in
  #327).
- **GOG GALAXY** is now treated as a launcher, not as a game.
- **Bosun and the website:** Bosun opens the site's pages in its own language; the website has a new look, its guide follows Bosun's
  language and has a page for the dials, and the Install page puts the AppImage steps and the udev rules step in evidence.
- **Diagnostics:** `galleond --measure-monitor` only reads what each screen answers about its brightness; `--measure-monitor-write`
  also writes one level. Neither opens the keyboard or the module.

## Installation and compatibility

Direct downloads: Windows Setup and ZIP, DEB (Ubuntu 24.04 and 26.04), RPM (Fedora 43, 44 and 45), Arch package and AUR, and AppImage; the
PPA and COPR provide updates. Existing profiles and personal settings are not overwritten. The supported Qt baseline remains 6.4.

## Limits to know

The dials were tried by the owner on one Windows 11 machine and on one Linux machine (Kubuntu, KDE Plasma 6.6), each with one external
monitor on DisplayPort: the volume, the module's brightness, the keyboard colours' brightness and the main screen's brightness. Not
checked yet: that the volume shown equals the one Windows shows, the duration of the level on the screen with and without a player,
a second screen, and the Linux desktops other than KDE Plasma (the main screen is then left alone).

On Linux, with a media player open, the left dial sets that player's volume and not the system volume. This is by design and is now
written in Bosun.

The GOG GALAXY change and the sky fix are covered by automated tests; they were not tried on hardware by us. The Windows Setup is not
code-signed (SmartScreen warns at the first launch).

If you start galleond from a build folder while a `galleoncore` package is installed, remove the package first: the widgets
installed under `/usr/share/galleoncore` are read before the ones of the build folder, and the level on the module's screen then does
not appear.

[Full changelog](https://github.com/Paullux/GalleonCore/compare/v1.0.1...v1.0.2)
