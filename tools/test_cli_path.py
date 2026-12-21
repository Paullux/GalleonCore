# SPDX-FileCopyrightText: 2026 Paul Woisard
# SPDX-License-Identifier: GPL-3.0-or-later
"""The decisions of the optional "command-line tools in the PATH" of the Windows Setup (tools/packaging/windows/cli-path.ps1).

The functions that decide what the PATH text becomes are pure; they are run with PowerShell (pwsh), which is not always on the machine: those tests
are then skipped. The Windows CI exercises the registry side and the Setup itself (tools/packaging/windows/test-setup.ps1).
"""
import json
import re
import shutil
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
WINDOWS = ROOT / "tools/packaging/windows"
HELPER = WINDOWS / "cli-path.ps1"
NSIS = (WINDOWS / "galleoncore.nsi").read_text(encoding="utf-8")
PWSH = shutil.which("pwsh") or next(iter(sorted(Path("/tmp").glob("claude-*/s/*/scratchpad/pwsh/pwsh"))), None)
FOLDER = r"C:\Users\Someone\AppData\Local\Programs\GalleonCore\cli"


def run(expression: str):
    """Evaluates a PowerShell expression with the functions of the helper loaded (dot-sourced, so the registry is not touched); returns it as JSON."""
    script = f". '{HELPER}' -Mode Probe -Folder '{FOLDER}'; ConvertTo-Json -Compress -InputObject ({expression})"
    done = subprocess.run([str(PWSH), "-NoProfile", "-NonInteractive", "-Command", script], capture_output=True, text=True, timeout=60, check=False)
    if done.returncode != 0:
        raise AssertionError(done.stderr)
    return json.loads(done.stdout)


@unittest.skipUnless(PWSH, "PowerShell is not installed")
class PathText(unittest.TestCase):
    def test_the_folder_is_added_once_at_the_end_and_the_other_entries_are_untouched(self):
        self.assertEqual(run(f"Add-PathFolder '%USERPROFILE%\\bin;C:\\Tools' '{FOLDER}'"), f"%USERPROFILE%\\bin;C:\\Tools;{FOLDER}")

    def test_a_path_that_has_the_folder_already_is_not_changed_by_adding_it_again_whatever_the_case_or_the_trailing_backslash(self):
        for text in (f"C:\\Tools;{FOLDER}", f"C:\\Tools;{FOLDER.upper()}\\", f'"{FOLDER}";C:\\Tools'):
            self.assertEqual(run(f"Add-PathFolder '{text}' '{FOLDER}'"), text)

    def test_the_folder_is_added_to_an_empty_path_without_a_leading_separator(self):
        self.assertEqual(run(f"Add-PathFolder '' '{FOLDER}'"), FOLDER)

    def test_removing_takes_out_every_copy_of_the_folder_and_nothing_else(self):
        text = f"%USERPROFILE%\\bin;{FOLDER};C:\\Tools;{FOLDER.lower()}\\"
        self.assertEqual(run(f"Remove-PathFolder '{text}' '{FOLDER}'"), "%USERPROFILE%\\bin;C:\\Tools")

    def test_removing_a_folder_that_is_not_there_leaves_the_text_byte_for_byte_the_same(self):
        text = "%USERPROFILE%\\bin;;C:\\Tools;"
        self.assertEqual(run(f"Remove-PathFolder '{text}' '{FOLDER}'"), text)

    def test_a_folder_that_only_starts_like_the_entry_is_not_taken_for_it(self):
        text = f"{FOLDER}-other;C:\\Tools"
        self.assertEqual(run(f"Remove-PathFolder '{text}' '{FOLDER}'"), text)
        self.assertEqual(run(f"Add-PathFolder '{text}' '{FOLDER}'"), f"{text};{FOLDER}")

    def test_only_a_full_windows_path_is_accepted_as_the_folder(self):
        accepted = (FOLDER, r"D:\Apps\GalleonCore setup test\cli")
        refused = ("cli", r"..\cli", r"C:\a\..\b", r"C:\a;C:\b", r"C:\%APPDATA%\cli", "C:\\a\"b", r"\\server\share\cli", "C:", "")
        for folder in accepted:
            self.assertTrue(run(f"Test-FolderArgument '{folder}'"), folder)
        for folder in refused:
            self.assertFalse(run(f"Test-FolderArgument '{folder}'"), folder)


class Wiring(unittest.TestCase):
    def test_the_option_is_off_by_default_and_the_user_path_is_the_only_one_touched(self):
        self.assertRegex(NSIS, r'Section /o "\$\(CliPathLabel\)" CliPath')
        self.assertNotIn("HKLM", NSIS)
        self.assertIn("CurrentUser", HELPER.read_text(encoding="utf-8"))
        self.assertNotIn("LocalMachine", HELPER.read_text(encoding="utf-8"))

    def test_the_uninstaller_takes_the_folder_out_of_the_path_even_if_the_option_was_unticked_later(self):
        uninstall = NSIS.split('Section "Uninstall"', 1)[1]
        self.assertRegex(uninstall, r'StrCpy \$PathMode "Remove"\s+Call un\.UpdatePath')
        self.assertRegex(NSIS, r'Section "-CliPathOff"')

    def test_the_folder_in_the_path_is_the_launcher_folder_not_the_one_with_the_qt_libraries(self):
        self.assertIn('-Folder "$INSTDIR\\cli"', NSIS)
        self.assertNotRegex(NSIS, r'-Folder "\$INSTDIR\\bin"')
        launcher = (WINDOWS / "cli/galleon-key-signal.cmd").read_text(encoding="utf-8")
        self.assertIn(r"%~dp0..\bin\galleon-key-signal.exe", launcher)

    def test_the_ci_puts_the_launcher_in_the_payload_so_that_the_uninstall_list_covers_it(self):
        workflow = (ROOT / ".github/workflows/windows-core.yml").read_text(encoding="utf-8")
        self.assertRegex(workflow, r"Copy-Item tools/packaging/windows/cli/galleon-key-signal\.cmd staging/cli/")
        self.assertLess(workflow.index("staging/cli/"), workflow.index("Build NSIS Setup"))

    def test_the_silent_switch_and_the_remembered_choice_preselect_the_section(self):
        self.assertIn('"/CLIPATH"', NSIS)
        self.assertRegex(NSIS, r'ReadRegDWORD \$0 HKCU "Software\\GalleonCore\\Installer" "CliPath"')
        self.assertRegex(NSIS, r"SelectSection \$\{CliPath\}")


if __name__ == "__main__":
    unittest.main()
