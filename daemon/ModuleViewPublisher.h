// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "ModuleViewState.h"

#include <QObject>
#include <QString>
#include <QTimer>

#include <functional>
#include <optional>

namespace galleond {

// Tells Bosun what the module shows (module-view.json, ModuleViewState.h): it looks at the module's page, theme and mode a few times a second and writes the file only when
// one of them changed, and again every HeartbeatSeconds so that a window opened later (or one that watches for a state gone stale) always finds a current one. What it samples is
// handed in as a function, so the publisher knows nothing of the pages or of the device and is tested with a fake; it reads no key and keeps no history: one value, overwritten.
// Ownership: a child of whoever creates it (main.cpp); the timer stops with it. Nothing waits: a write is one small atomic file replacement.
class ModuleViewPublisher : public QObject
{
    Q_OBJECT

public:
    using Sampler = std::function<ModuleView()>;  // page, theme and mode now (its `time` is ignored)
    using Clock = std::function<qint64()>;        // seconds since 1970
    static constexpr int SampleIntervalMs = 250;
    static constexpr qint64 HeartbeatSeconds = 15; // well under ModuleViewMaxAgeSeconds

    ModuleViewPublisher(Sampler sampler, QString path, Clock clock, QObject *parent = nullptr);

    void start() { m_timer.start(); }
    // One look; public for the tests.
    void tick();

private:
    Sampler m_sampler;
    QString m_path;
    Clock m_clock;
    QTimer m_timer;
    std::optional<ModuleView> m_written;
};

} // namespace galleond
