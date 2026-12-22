# GalleonCore 1.0.1

A small release on top of 1.0.0: a way to leave the Stream Deck module to another program, one more key-signal effect, an optional command-line entry in the Windows Setup, and one more
product id for the module. Nothing in your settings changes unless you choose it.

## What's new since 1.0.0

- **Keyboard only.** `galleond --keyboard-only` runs the keyboard side without ever opening, writing to or keeping alive the Stream
  Deck module, so another program (for example the Elgato app) can keep it. A **Keyboard only** switch in Bosun's Keyboard tab saves
  the choice (off by default): galleond reads it when it starts, so it is the same from Bosun, at login or as a service, and the
  option on the command line still wins. While it is on, Bosun hides the tabs that are only about the module. The option comes from
  a proposal by Aaryush1 (issue #111).
- **A slow "breathe" effect for key signals** (`galleon-key-signal --effect breathe`, D-Bus `Set`, and a **Breathe** button in Bosun's "Try a signal" panel), next to `steady` and
  `pulse`: one breath every 4 seconds, for "waiting for you, no hurry". Also from Aaryush1. It only sets a colour over time: nothing
  about the keyboard or the keys pressed is ever returned to the program that asks.
- **Windows Setup: optional command-line tools in the PATH.** A new unticked choice, "Add the command-line tools to the PATH (current user)", lets you type `galleon-key-signal` (without `.exe`) in any new terminal. It adds one folder to your user PATH only, keeps your other entries, is kept at upgrades, and is removed exactly at uninstall.
- **Another product id for the module:** the Stream Deck module is also looked for under `1b1c:2b4b`, as reported in issue #291. This
  is not yet confirmed on a physical module with that id.
- **Licence notices:** the bundled MIT headers are declared in the Debian copyright and the Arch licence list.

## Installation and compatibility

Direct downloads: Windows Setup and ZIP, DEB (Ubuntu 24.04 and 26.04), RPM (Fedora 43, 44 and 45), Arch package and AUR, and AppImage; the
PPA and COPR provide updates. Existing profiles and personal settings are not overwritten. The supported Qt baseline remains 6.4.

## Limits to know

The Keyboard only switch and the `breathe` effect were checked by automated tests and a full validation (GCC, Clang with ASan and
UBSan, fuzzing, clang-tidy), not yet on a physical keyboard or module. The Keyboard only mode does not yet cover the screensavers:
the screensaver tab is hidden while it is on, because galleond plays no screensaver without the module.

The command-line PATH option was installed, used and uninstalled by hand on one Windows machine (the other PATH entries were left unchanged), and passes the automated Setup test; keeping the choice across an upgrade is only covered by that automated test so far. The MSIX test package is not published.

[Full changelog](https://github.com/Paullux/GalleonCore/compare/v1.0.0...v1.0.1)
