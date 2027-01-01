# SPDX-FileCopyrightText: 2026 Paul Woisard
# SPDX-License-Identifier: GPL-3.0-or-later
"""The winget manifests describe one release consistently and point at a real Setup of that release."""

import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BASE = ROOT / "tools/packaging/windows/winget/manifests/p/Paullux/GalleonCore"


def fields(path):
    """Top-level `Key: value` pairs of a manifest (enough for the checks; no YAML library needed)."""
    out = {}
    for line in path.read_text(encoding="utf-8").splitlines():
        match = re.match(r"^\s*-?\s*([A-Za-z0-9]+): (.+)$", line)
        if match:
            out.setdefault(match.group(1), match.group(2).strip())
    return out


class WingetManifests(unittest.TestCase):
    def releases(self):
        found = sorted(p for p in BASE.iterdir() if p.is_dir())
        self.assertTrue(found)
        return found

    def test_the_three_files_name_the_same_package_and_version(self):
        for release in self.releases():
            files = sorted(release.glob("*.yaml"))
            self.assertEqual(
                [f.name for f in files],
                ["Paullux.GalleonCore.installer.yaml", "Paullux.GalleonCore.locale.en-US.yaml", "Paullux.GalleonCore.yaml"],
            )
            for f in files:
                values = fields(f)
                self.assertEqual(values["PackageIdentifier"], "Paullux.GalleonCore", f.name)
                self.assertEqual(values["PackageVersion"], release.name, f.name)
                self.assertEqual(values["ManifestVersion"], "1.28.0", f.name)  # the repository accepts 1.12 and newer (review of PR #516439)

    def test_the_installer_is_the_setup_of_that_release_with_a_checksum(self):
        for release in self.releases():
            values = fields(release / "Paullux.GalleonCore.installer.yaml")
            self.assertEqual(
                values["InstallerUrl"],
                f"https://github.com/Paullux/GalleonCore/releases/download/v{release.name}/"
                f"GalleonCore-{release.name}-Windows-x86_64-Setup.exe",
            )
            self.assertRegex(values["InstallerSha256"], r"^[0-9A-F]{64}$")
            self.assertEqual(values["InstallerType"], "nullsoft")
            self.assertEqual(values["Scope"], "user")

    def test_the_installer_does_not_repeat_the_package_version_as_display_version(self):
        # A reviewer of microsoft/winget-pkgs asked for it (PR #516439): the same value in both is not recommended, so DisplayVersion is left out.
        for release in self.releases():
            values = fields(release / "Paullux.GalleonCore.installer.yaml")
            self.assertNotEqual(values.get("DisplayVersion"), values["PackageVersion"], release.name)

    def test_the_locale_manifest_links_the_privacy_page_of_the_website(self):
        # Policy 1.5.1 of the winget repository: the established privacy policy is surfaced as PrivacyUrl (review of PR #516439).
        page = (ROOT / "site/privacy.html").is_file()
        self.assertTrue(page)
        for release in self.releases():
            values = fields(release / "Paullux.GalleonCore.locale.en-US.yaml")
            self.assertEqual(values["PrivacyUrl"], "https://galleoncore.xyz/privacy", release.name)

    def test_the_uninstall_entry_matches_what_the_setup_writes(self):
        nsi = (ROOT / "tools/packaging/windows/galleoncore.nsi").read_text(encoding="utf-8")
        for release in self.releases():
            values = fields(release / "Paullux.GalleonCore.installer.yaml")
            self.assertIn(f'Uninstall\\{values["ProductCode"]}" "DisplayName" "{values["DisplayName"]}"', nsi)
            self.assertIn(f'"Publisher" "{values["Publisher"]}"', nsi)


if __name__ == "__main__":
    unittest.main()
