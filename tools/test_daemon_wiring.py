# SPDX-FileCopyrightText: 2026 Paul Woisard
# SPDX-License-Identifier: GPL-3.0-or-later

"""Source checks on daemon/main.cpp: what no unit test can see.

main() wires the daemon. A call put by mistake under a platform #if is compiled on one system and silently absent on the other: the
restore of the live lighting once landed inside the Windows-only block, so on Linux galleond never wrote its memory file, and every
test passed. These checks read the preprocessor structure of the file and fail for such a call.
"""

import pathlib
import re
import unittest

MAIN = pathlib.Path(__file__).resolve().parent.parent / "daemon" / "main.cpp"

# Calls that every platform must make.
EVERYWHERE = ("setUpLightingRestore(", "nightMode.resume(", "galleond::NightController nightMode(", "lighting.setNight(", "galleond::KeySignalsService keySignals(", "lighting.setSessionEndingCheck(", "galleond::KeyGlowDriver keyGlow(")


def platform_conditions_around(lines, index):
    """The preprocessor conditions (as text) that enclose line `index`, outermost first. An #else keeps the condition it belongs to."""
    stack = []
    for line in lines[:index]:
        text = line.strip()
        if re.match(r"#\s*if(n?def)?\b", text):
            stack.append(text)
        elif re.match(r"#\s*elif\b", text) or re.match(r"#\s*else\b", text):
            if stack:
                stack[-1] += " / " + text
        elif re.match(r"#\s*endif\b", text):
            if stack:
                stack.pop()
    return stack


class TestDaemonWiring(unittest.TestCase):
    def setUp(self):
        self.lines = MAIN.read_text(encoding="utf-8").splitlines()

    def test_the_conditions_around_a_line_are_found(self):
        lines = ["a", "#ifdef Q_OS_WIN", "b", "#else", "c", "#endif", "d", "#ifdef X", "e", "#endif"]
        self.assertEqual(platform_conditions_around(lines, 0), [])
        self.assertEqual(platform_conditions_around(lines, 2), ["#ifdef Q_OS_WIN"])
        self.assertEqual(platform_conditions_around(lines, 4), ["#ifdef Q_OS_WIN / #else"])  # the else of a platform block is still under it
        self.assertEqual(platform_conditions_around(lines, 6), [])
        self.assertEqual(platform_conditions_around(lines, 8), ["#ifdef X"])

    def test_the_calls_every_platform_must_make_are_not_under_a_platform_condition(self):
        for call in EVERYWHERE:
            found = [i for i, line in enumerate(self.lines) if call in line and not line.strip().startswith("//")]
            self.assertTrue(found, f"daemon/main.cpp no longer calls {call}")
            for i in found:
                platform = [c for c in platform_conditions_around(self.lines, i) if "Q_OS_" in c]
                self.assertEqual(platform, [], f"daemon/main.cpp line {i + 1}: {call} is under a platform condition {platform}: it would be missing on the other system")

    def test_windows_reaches_the_key_signals_through_the_local_endpoint_and_only_there(self):
        calls = [i for i, line in enumerate(self.lines) if "connectKeySignals(" in line and not line.strip().startswith("//")]
        self.assertEqual(len(calls), 1, "daemon/main.cpp must connect the key signals to the local endpoint exactly once")
        self.assertTrue(any("Q_OS_WIN" in c for c in platform_conditions_around(self.lines, calls[0])), "the local endpoint is the way in on Windows only")

    def code_lines(self, needle):
        return [i for i, line in enumerate(self.lines) if needle in line and not line.strip().startswith("//")]

    def test_the_key_glow_is_started_by_its_driver_once_with_the_source_of_each_system(self):
        # The glow reads the key presses (docs/KEY_GLOW.md): the driver is the one place that starts the source, so it is built exactly once, on every system; only the source
        # differs: the hidraw node on Linux, Raw Input on Windows.
        made = self.code_lines("galleond::KeyGlowDriver keyGlow(")
        self.assertEqual(len(made), 1, "daemon/main.cpp must build the key glow driver exactly once")
        self.assertEqual([c for c in platform_conditions_around(self.lines, made[0]) if "Q_OS_" in c], [], "the driver exists on every system: it is not under a platform condition")
        windows = self.code_lines("galleond::WindowsRawKeyPressSource keyGlowSource")
        linux = self.code_lines("galleond::HidrawKeyPressSource keyGlowSource")
        self.assertEqual((len(windows), len(linux)), (1, 1), "one source of key presses for each system")
        self.assertTrue(any(c.startswith("#ifdef Q_OS_WIN") and "#else" not in c for c in platform_conditions_around(self.lines, windows[0])), "Raw Input is the source of Windows")
        self.assertTrue(any(c.startswith("#ifdef Q_OS_WIN") and "#else" in c for c in platform_conditions_around(self.lines, linux[0])), "the hidraw node is the source of every other system")
        # The source is named where it is made (once for each system) and where the driver is given it. Nothing else of main() touches it, so nothing else starts it.
        self.assertEqual(len(self.code_lines("keyGlowSource")), 3, "only the driver may start the source of key presses")

    def test_the_driver_looks_again_when_the_lighting_goes_on_or_off_and_the_choice_is_the_file_bosun_writes(self):
        refresh = [i for i in self.code_lines("keyGlow.refresh()") if "activeChanged" in "".join(self.lines[max(0, i - 2) : i + 1])]
        self.assertTrue(refresh, "the glow must be looked at again whenever the lighting goes on or off")
        driver = self.code_lines("galleond::KeyGlowDriver keyGlow(")[0]
        self.assertIn("keyGlowChoice(galleond::keyGlowAccessPath())", self.lines[driver], "the choice is read from key-glow.json, written by Bosun only")

    def test_the_lighting_trace_is_paused_while_the_keys_glow(self):
        paused = [i for i in self.code_lines("setPaused(watching)")]
        self.assertEqual(len(paused), 1, "the diagnostic trace must be paused while the key glow watches the keys")
        self.assertTrue(any("lightingTrace" in line for line in self.lines[paused[0] - 2 : paused[0] + 1]))


class TestKeyboardOnlyNeverOpensTheModule(unittest.TestCase):
    """`galleond --keyboard-only` must leave the Stream Deck module alone (it belongs to another program, such as the Elgato app).

    No unit test runs main(), so these checks read its text: the module is opened only when the mode is off, the controllers that
    draw on it are built only behind `usePages` (false in this mode) and the two always-built ones are given no deck.
    """

    def setUp(self):
        self.text = MAIN.read_text(encoding="utf-8")
        self.lines = self.text.splitlines()

    def test_the_saved_choice_is_read_when_galleond_starts_before_the_widgets_are_looked_up(self):
        match = re.search(r"const bool keyboardOnly = galleond::keyboardOnlyChosen\([^;]*readKeyboardOnly\(galleond::keyboardOnlyPath\(\)\)\);", self.text)
        self.assertIsNotNone(match, "the decision uses the file Bosun writes")
        self.assertLess(match.start(), self.text.index("const QString widgetFile = defaultWidgetFile("))

    def test_the_pages_are_off_in_the_keyboard_only_mode(self):
        self.assertRegex(self.text, r"const bool usePages = [^;]*!keyboardOnly;")

    def test_the_module_is_opened_at_start_only_when_the_mode_is_off_on_every_platform(self):
        opens = re.findall(r"(?:const bool|constexpr bool) openImmediately = ([^;]*);", self.text, flags=re.S)
        self.assertEqual(len(opens), 2, "one definition for Windows, one for the other systems")
        for expression in opens:
            self.assertIn("!keyboardOnly", expression)

    def test_the_controllers_that_draw_on_the_module_are_built_only_behind_the_pages(self):
        found = 0
        for index, line in enumerate(self.lines):
            if "make_unique<galleond::" in line and "(&deck" in line:
                found += 1
                indent = len(line) - len(line.lstrip())
                guard = next(l for l in reversed(self.lines[:index])
                             if l.strip().startswith("if (") and len(l) - len(l.lstrip()) < indent)
                self.assertTrue("usePages" in guard or "pages" in guard, f"line {index + 1}: {line.strip()} is under {guard.strip()}")
        self.assertGreaterEqual(found, 3, "pages, screensaver and the rain on the module")

    def test_the_refusal_of_incompatible_options_comes_before_anything_is_looked_up(self):
        # The package builds (RPM) have no widgets in the tree: when the widgets were looked up first, the program stopped there with
        # "WallpaperClock.qml not found" and the refusal was never reached. A test that runs the program cannot see it, a build tree always has them.
        refusal = self.text.index("--keyboard-only never opens the module")
        self.assertLess(refusal, self.text.index("const QString widgetFile = defaultWidgetFile("))
        self.assertLess(refusal, self.text.index("galleon::StreamDeck deck;"))

    def test_the_screen_and_the_night_are_given_no_deck_in_the_mode(self):
        self.assertIn("moduleDeck = keyboardOnly ? nullptr : &deck;", self.text)
        self.assertIn("galleond::ScreenController controller(moduleDeck,", self.text)
        self.assertIn("galleond::NightController nightMode(moduleDeck,", self.text)


if __name__ == "__main__":
    unittest.main()
