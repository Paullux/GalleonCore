// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "MediaController.h"

#include <cstdint>
#include <memory>
#include <optional>

namespace galleond {

struct SmtcSnapshot
{
    MediaController::State state = MediaController::State::NoPlayer;
    NowPlaying track;
    bool shuffle = false;
    MediaController::Loop loop = MediaController::Loop::None;
    std::uint64_t session = 0;
};

enum class SmtcAction { PlayPause, Next, Previous, Stop, Seek, Shuffle, Repeat, Restart, Volume, Mute };
struct SmtcCommand
{
    SmtcAction action;
    int value = 0; // signed seconds for Seek, percentage points for Volume
    std::uint64_t session = 0;
};

// All methods run on one worker thread, including apartment setup and teardown.
// Implementations must bound external operations; no Qt UI objects live here.
class SmtcSession
{
public:
    virtual ~SmtcSession() = default;
    virtual void start() {}
    virtual void stop() noexcept {}
    [[nodiscard]] virtual SmtcSnapshot read() = 0;
    // Runs one command. After a Volume command it returns the level now in force, 0 to 100, so that the screen can
    // show it; for any other command, and when the level is unknown, it returns nothing.
    virtual std::optional<int> command(const SmtcCommand &command) = 0;
};

[[nodiscard]] std::unique_ptr<SmtcSession> createNativeSmtcSession();

} // namespace galleond
