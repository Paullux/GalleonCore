// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <DialActionSettings.h>

#include <QString>

namespace bosun {

// The sentence under "Actions without a press": what the two dials do now, from the choices as saved. One line for each dial, so no
// sentence is built word by word (a list of names joined by commas is the only join, and it reads the same in the four languages of
// the window). The brightness of the main screen is applied on Windows only for now: elsewhere it is left out of the list of what
// the right dial sets, and the sentence says so. Pure but for the installed translators; no device is read.
[[nodiscard]] QString dialActionsSummary(const galleond::DialActionSettings &settings, bool mainScreenApplied);

} // namespace bosun
