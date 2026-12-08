// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "InputActivity.h"

#include <QObject>

#include <functional>

namespace galleond {

// The second half of the "module + keyboard" screensaver: while the keyboard follows the screensaver (ScreensaverFollower), any action at the computer (keyboard or
// mouse) ends the screensaver on both devices, like it does for the hidden green rain. "Module only" (the keyboard does not follow) watches nothing: a key or a dial of
// the module ends it, as before.
//
// Privacy: the source (InputActivity.h) only knows that "the session was idle, then used again", from the idle time the system gives. Which key, which button, where,
// how many times and in what order are never known, and nothing is kept or logged. It watches only while the keyboard follows, and stops with it. No new API.
//
// Ownership and threads: `source` is not owned and must outlive this object; everything runs on the thread of the daemon.
class ScreensaverActivityWake : public QObject
{
    Q_OBJECT

public:
    // `follows` says whether the keyboard follows the screensaver that has just started (ScreensaverFollower::following, read after it chose).
    ScreensaverActivityWake(InputActivitySource &source, std::function<bool()> follows, QObject *parent = nullptr);

public Q_SLOTS:
    // The screensaver starts (true) or ends (false). Watching starts only if the keyboard follows it, and ends at once with the screensaver.
    void setScreensaverActive(bool active);

Q_SIGNALS:
    // An action was seen while the keyboard followed: the screensaver ends. Said once per watch.
    void wakeRequested();

private:
    InputActivitySource &m_source;
    std::function<bool()> m_follows;
};

} // namespace galleond
