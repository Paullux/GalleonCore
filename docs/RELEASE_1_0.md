<!--
SPDX-FileCopyrightText: 2026 Paul Woisard
SPDX-License-Identifier: GPL-3.0-or-later
-->

# Exit checklist for GalleonCore 1.0.0

What has to be true before `v1.0.0` is tagged. The decisions are the maintainer's (27 November 2026); the state is
written as it is, and **nothing is marked "seen on the device" without the maintainer's report**. This file is the
checklist; [`ROADMAP.md`](../ROADMAP.md) (French) keeps the history and the design notes.

**State on 11 December 2026: every item of section 1 is developed and tested.** What is left before the tag is in section 5.

The 1.0.0 meaning (14 November 2026): full control of the Stream Deck module (declared done) **and** full control of
the RGB keyboard.

## 1. In the 1.0 (decided 27 November 2026)

| Item | State | Needs the keyboard? |
| --- | --- | --- |
| Keyboard effects engine (`*.keys-fx`), then the gaming mode | **Done** (code, tests, guide). Linux recipe rows 2.3 and 3.3 are `Pass` (9 December 2026); the Windows rows are in section 3 | yes |
| Module screensaver synchronised on the keyboard (one box, off by default) | **Done** (code, tests). Linux recipe rows 1.1 to 1.11 are `Pass` (row 1.8 after its fix of 10 December 2026); Windows: a night run of 10 December 2026 showed no end of the screensaver and no HID error for 1 h 35 | yes |
| Faithful keyboard preview in Bosun (same rendering as the real keyboard) | **Done** (code, tests). Linux recipe section 2 (4 rows) is `Pass` | yes |
| Live lighting, brightness and 24 h curve, lights off until morning, rings colours, key signals, keys glow under your fingers | Done in code and tests; device and Windows results are the rows of section 3. In the 1.0.0 the wording "experimental" is dropped | already tried on the keyboard |

**Rule for the synchronised screensaver (27 November 2026, corrected 28 November):** it never starts when everything is
black. Today that is "lights off until morning", which already keeps the module's screensaver (and the green rain) from
starting (`daemon/main.cpp`), and which blacks the keyboard too when the live lighting is on. There is **no other "black"
for the module**: `galleond` changes the module's brightness only for the night (`NightController`), so a module
screensaver at "0 %" does not exist; the keyboard brightness (slider, 24 h curve) and the rings level only dim the
keyboard and the rings. When the synchronised screensaver exists, its keyboard part must also stay off when the
keyboard is black (brightness 0, level 0 or the night). When it is black, the stop applies to the module, the rings and
the keyboard together; for the keyboard through the live lighting (black frames held by `galleond`), never through the
keyboard's own brightness property, which the keyboard keeps after an unplug.

Each new item comes with its own pull request, tests, and the privacy review of `AGENTS.md` (an effect that reacts to
key presses is reviewed again: a frame that lights a given key reveals that it was pressed).

## 2. Not in the 1.0 (moves to 1.1)

- Adjustable duration of the glow fade (fixed 1.5 s today).
- Items B, C, D, F, G and I of the list in issue #111 (their author said they can wait).

## 3. Windows acceptance

Source of truth: [`WINDOWS_ACCEPTANCE.md`](WINDOWS_ACCEPTANCE.md) and its **Progress** table. Decision: **every `R`
(required) row is `Pass`, or is explicitly deferred to 1.1 by the maintainer, row by row, with the reason written in the
row.** Advisory (`A`) rows do not block.

State on 2 December 2026 (66 rows, 63 `Pass`, 0 `Fail`, 3 `Not run`): **every required (`R`) row is `Pass`.** The three rows
left are advisory and do not block: 7.3 (the helper of Aaryush1 is not available), 9.6 (no other keyboard) and 9.7 (the owner
could not run it). The rows were run on earlier Setups (CI runs 428 to 499), all on one machine: the release candidate
re-checks them on the exact build (section 5).

The numbers come from the table on the date above; if they differ from the table, the table is right.

## 4. Other conditions

- **Full validation** (`tools/check.py full`) of the exact tree of the release commit, and all CI checks green.
- **Website:** remove the "under construction" marks of the lighting section the day 1.0.0 is published (the elements
  with `data-under-construction`, in four languages), and re-read its "experimental, off by default" wording.
  `tools/test_site_under_construction.py` fails from version 1.0.0 until it is done.
  **Done on 11 December 2026:** the marks are gone and the "experimental" wording is dropped from the site, Bosun and the READMEs.
- **Version and notes:** version in `CMakeLists.txt`, changelogs (DEB, RPM), release notes in the four languages.
  **State on 11 December 2026:** version 1.0.0, DEB and RPM changelogs done; the release notes (`RELEASE_1.0.0.md`) are in English with a
  French summary only, the German and Spanish versions are not written (decision of the maintainer: write them or release without).
- **Windows Setup stays unsigned** (SignPath declined on 26 November 2026): the release notes keep saying that
  SmartScreen warns on first launch. Not a blocker.
- **Translations:** German and Spanish are released as "prepared with AI assistance, native review welcome" if nobody
  has reviewed them (decision of 27 November 2026; review requests are issues #181 and #182). They do not block.
- **Open points to close or write down:** the `build-test` job time limit (30 minutes, left as is unless decided
  otherwise), the unknown cause of the occasional `deploy-pages` "Found 0 artifact(s)" (a diagnostic is in the
  workflow), endurance tests of `galleond`.

## 5. Order of work

1. **Tidy the evidence: done.** The Windows rows (section 3) and the Linux recipe ([`LINUX_ACCEPTANCE.md`](LINUX_ACCEPTANCE.md): 21 `Pass`, 0 `Fail`, 1
   not run, every `R` row `Pass`) were run by the maintainer and recorded with their own pull requests.
2. **The three items of section 1: done**, one pull request each (and the fix of Linux row 1.8).
3. **Release candidate:** a full validation of the exact tree of the release commit with all CI checks green (`tools/check.py full`),
   then the tag `v1.0.0` (the tag must equal the version of `CMakeLists.txt`). Left to the maintainer on the day of the tag: the
   publication settings of the Linux packages (`ENABLE_LINUX_PUBLISH` and the PPA/COPR secrets), and the decision on the release notes in German and Spanish
   (section 4).
4. **After the tag:** check that the packages and the website show 1.0.0, then the announcements.
