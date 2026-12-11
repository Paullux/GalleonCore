<!--
SPDX-FileCopyrightText: 2026 Paul Woisard
SPDX-License-Identifier: GPL-3.0-or-later
-->

# Linux acceptance checklist (before 1.0)

Hand tests on the **real Linux machine with the real hardware** (keyboard `1b1c:2b0c`, module `1b1c:2b18`), for the
items of 1.0 added after the Windows recipe ([`WINDOWS_ACCEPTANCE.md`](WINDOWS_ACCEPTANCE.md)): the screensaver on the
keyboard, the preview of the keyboard, one state everywhere, and the same interface as on Windows. The results below
are the **owner's, as he wrote them** (9 December 2026); nothing is filled in by anyone else. The tester's French
notes are translated here. Raw logs are not copied: they hold a user name and file paths.

## How to use it

- Follow the rows in order. Write only what you saw: `Pass`, `Fail`, `Not run`, `Blocked` (with the reason).
- `R` = required for 1.0, `A` = advisory.
- A `Fail` gets a GitHub issue (link it in Notes). Do not retry until it passes: record the failure, then the retry as a new line.
- No screenshots of anything private (user name, paths, games, covers of others).

## Progress

| Section | Rows | Pass | Fail | Blocked | Not run |
| --- | --- | --- | --- | --- | --- |
| 0. Environment | 1 | 0 | 0 | 0 | 1 |
| 1. Screensaver on the keyboard | 11 | 11 | 0 | 0 | 0 |
| 2. Preview of the keyboard in Bosun | 4 | 4 | 0 | 0 | 0 |
| 3. Same interface as Windows | 6 | 6 | 0 | 0 | 0 |
| **Total** | **22** | **21** | **0** | **0** | **1** |

**Row 1.8 was `Fail` on the first run and is `Pass` after the fix of that PR** (`LightingController::followColours` refuses to follow at brightness 0). Every `R` row is `Pass`. Row 1.10 (class `A`) is `Pass` with a reserve, see its note. The only row not run is section 0 (environment).

## 0. Environment

Not filled in (the tester did not write it). Linux logs come from `journalctl --user -u galleond.service`.

## 1. Screensaver on the keyboard

| # | Req. | Steps | Expected | Result | Notes |
| --- | --- | --- | --- | --- | --- |
| 1.1 | R | In Bosun turn on the setting "the keyboard follows the screensaver". | The setting shows as on and its state stays visible. | Pass | Nothing in particular. |
| 1.2 | R | Leave the computer idle until the module's screensaver starts. | The keyboard follows the module's screensaver. | Pass | Nothing in particular. |
| 1.3 | R | During the screensaver, change the keyboard's look in Bosun. | The change is applied without a flash. | Pass | Nothing in particular. |
| 1.4 | R | During the screensaver, press a key (then another time, move the mouse). | The screensaver ends **on the module and on the keyboard at once**. | Pass | Nothing in particular. |
| 1.5 | R | A few seconds before it would start, press a key or move the mouse. | The start is postponed. | Pass | After 50 s of rest the tester pressed a key; the screensaver then started at 1 min 51 s. |
| 1.6 | R | After it ends. | Module and keyboard are back to normal; no key stays lit. | Pass | Nothing in particular. |
| 1.7 | R | Turn on "lights off until morning", wait idle. | Neither the module's screensaver nor the green rain starts; the keyboard stays black. | Pass | Nothing in particular. |
| 1.8 | R | Set the keyboard brightness to 0, wait idle. | The keyboard part of the screensaver does not start. | **Pass** | First run: **Fail**, the keyboard lit up when the extended screensaver (the "veille étendue") started. Fixed in this PR; run again by the owner on 10 December 2026 with the fixed build: the screensaver starts and the keyboard stays off at brightness 0, and putting the brightness back to 100% behaves as expected. |
| 1.9 | A | Set the dial rings level to 0, wait idle. | The screensaver does not light the rings. | Pass | Nothing in particular. |
| 1.10 | A | Leave idle for a long time (hours), then wake the computer. | Screens and keyboard come back normally. | Pass | 10 December 2026: from 07:48 to 19:04, with the screensaver on and nobody at home. `galleond` kept the same process from 07:30 to 19:17, with no error or warning, and the keyboard came back when the owner returned. **Reserve:** the screensaver ended and started again 12 times while nobody was at the desk (the journal records no reason on Linux; a sensitive mouse or vibration is suspected, not proven). |
| 1.11 | R | After a screensaver, read the log: `journalctl --user -u galleond.service --since "10 min ago"`. | The lines `galleond: screensaver on` then `galleond: screensaver off` are there. (The reason of the end is recorded on Windows only.) | Pass | `screensaver on` then `screensaver off` are in the log, twice, with the title of the video; no reason of the end, which Linux does not record. The row was reworded on 9 December from "a line `screensaver ended: …`", which exists on Windows only. |

## 2. Preview of the keyboard in Bosun

| # | Req. | Steps | Expected | Result | Notes |
| --- | --- | --- | --- | --- | --- |
| 2.1 | R | Keyboard tab, in each of the three modes (Legacy, GalleonCore, Custom effects). | The drawing shows the effect in force (its background), not an old state. | Pass | Nothing in particular. |
| 2.2 | R | Change the page shown on the module (tab of Bosun, or key). | The module's thumbnail follows the page the module shows. | Pass | Nothing in particular. |
| 2.3 | R | Change the effect in force. | The keyboard drawing, the thumbnail and the preview of a game profile all follow the same state. | Pass | Nothing in particular. |
| 2.4 | A | Compare the drawing with the real keyboard. | Write what differs (colours, brightness, the keys lit). | Pass | "OK", nothing in particular. |

## 3. Same interface as Windows

| # | Req. | Steps | Expected | Result | Notes |
| --- | --- | --- | --- | --- | --- |
| 3.1 | R | List the tabs and the labels of Bosun. | Same tabs and labels as on Windows (write each difference). | Pass | Nothing in particular. |
| 3.2 | R | In each language (English, French, German, Spanish), click Help on three tabs. | The browser opens the guide page of that tab, in that language. | Pass | Nothing in particular. |
| 3.3 | R | Choose an effect for a game, start the game, quit it. | Its keys are lit during the game, and the normal look returns afterwards. | Pass | Request: say, in the settings and in the guide, that games must be started from a launcher such as Heroic or Steam (done in the Gaming tab and the game-mode guide page, PR 283). |
| 3.4 | R | Turn the glow under the fingers on, pick a colour, turn it off. | It glows and fades, the colour is kept when it is off, nothing lights when off. | Pass | Nothing in particular. |
| 3.5 | R | Stop `galleond` (end the process), then start it again. | The keyboard goes back to its own mode when it stops; nothing was written to its memory. | Pass | Done by a kill of the process. |
| 3.6 | A | Change the language, close and open Bosun. | The choice is remembered. | Pass | Persistence confirmed. |
