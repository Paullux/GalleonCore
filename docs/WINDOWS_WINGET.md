<!--
SPDX-FileCopyrightText: 2026 Paul Woisard
SPDX-License-Identifier: GPL-3.0-or-later
-->

# Publishing the Setup on winget

The Windows Setup (`GalleonCore-<version>-Windows-x86_64-Setup.exe`, NSIS, per user, silent with `/S`) is described for
winget by three manifests in `tools/packaging/windows/winget/manifests/p/Paullux/GalleonCore/<version>/`. They follow the
layout of the community repository `microsoft/winget-pkgs` (`manifests/p/Paullux/GalleonCore/<version>/`), so the folder
can be copied there as it is.

Status (24 December 2026): manifests for 1.0.1 written and checked by `tools/test_winget_manifest.py` (same version everywhere, URL of the
release, SHA-256 of the published Setup, uninstall entry as written by `galleoncore.nsi`). The owner validated them with
`winget validate`, installed from them locally, accepted Microsoft's CLA and submitted them as `microsoft/winget-pkgs#516439`.
**The pull request is in review and not merged**: nothing here says the package is accepted or installable by `winget install`.

## Submit a version (on Windows)

1. Check the files: `winget validate --manifest <folder of the version>`.
2. Try the install locally: `winget settings --enable LocalManifestFiles`, then
   `winget install --manifest <folder of the version>`, then `winget uninstall GalleonCore`. The Setup is not signed:
   SmartScreen may warn, and the validation of Microsoft runs an antivirus and SmartScreen check too.
3. Submit: fork `microsoft/winget-pkgs`, copy the version folder to `manifests/p/Paullux/GalleonCore/<version>/`, open
   the pull request (title `New package: Paullux.GalleonCore version 1.0.1`). Or, with `wingetcreate`
   (`winget install wingetcreate`), `wingetcreate submit <folder>` after `wingetcreate token --store` (it asks the
   owner to sign in to GitHub in the browser; never paste a token anywhere else).
4. The bot validates the pull request (installation in a sandbox, antivirus, policy). A first package may also get a
   human review. Answer what the moderators ask on the pull request.

## Next versions

For each release: copy the previous folder to the new version, change `PackageVersion` in the three files, `ReleaseDate`,
`InstallerUrl`, `InstallerSha256` (the value published in `Windows-Setup-SHA256SUMS`, in upper case),
and `ReleaseNotesUrl`. Or `wingetcreate update Paullux.GalleonCore --version <version> --urls <Setup URL> --submit`.
Keep the manifests on schema `1.28.0` (the repository accepts `1.12` and newer; `wingetcreate` 1.28 writes it) and keep `PrivacyUrl: https://galleoncore.xyz/privacy` in the locale manifest, as the moderators asked (PR #516439). Do not keep `AppsAndFeaturesEntries/DisplayVersion`: it repeats `PackageVersion`, and a reviewer of `microsoft/winget-pkgs` asked for it to be
removed (PR #516439), so check that `wingetcreate` did not add it. A silent upgrade keeps the choices of the first install (the Setup remembers the
command-line PATH box; `/CLIPATH` asks for it in a silent install).

## What winget does with it

`winget install Paullux.GalleonCore` downloads the Setup from the GitHub release, checks the SHA-256, runs it silently
for the current user and relies on the uninstall entry `GalleonCore` (`ProductCode`) for `winget uninstall` and
`winget upgrade`. The package identifier, `Paullux.GalleonCore`, is a proposal: it is checked by the moderators when
the pull request is opened.
