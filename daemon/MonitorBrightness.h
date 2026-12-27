// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QObject>
#include <QThreadPool>
#include <QTimer>

#include <memory>
#include <optional>

namespace galleond {

class PagesController;

// The main screen's brightness, as a level from 0 to 100. The platform answers it (DDC/CI, VCP code 0x10: the Monitor Configuration API on Windows, the tools of
// the system on Linux); this interface is all that galleond needs from it. Both calls may take a long time (a DDC/CI write is slow, from about 50 ms to a second,
// and some screens keep it in their own memory), so they are only ever made from MonitorBrightnessLink's own thread, never from the device loop.
class MonitorDevice
{
public:
    virtual ~MonitorDevice() = default;
    // The level the screen holds, or nothing when it does not answer (no DDC/CI, a dock or an adapter that does not pass it, the screen of a laptop).
    [[nodiscard]] virtual std::optional<int> readPercent() = 0;
    // Sets the level; false when the screen refused or did not answer.
    [[nodiscard]] virtual bool writePercent(int percent) = 0;
};

// No platform backend: the screen never answers, so the box stays unavailable and nothing is ever written. What galleond uses where no backend is built.
class NoMonitor final : public MonitorDevice
{
public:
    [[nodiscard]] std::optional<int> readPercent() override { return std::nullopt; }
    [[nodiscard]] bool writePercent(int /*percent*/) override { return false; }
};

// DDC/CI gives a value and a maximum of the screen's own (VCP 0x10 reports "current" and "maximum", often 100, not always). These are the two conversions:
// pure, rounded to the nearest, and clamped; a maximum that is not above 0 is not a screen that answered, so there is no level.
[[nodiscard]] std::optional<int> percentOfRaw(int raw, int maximum);
[[nodiscard]] std::optional<int> rawOfPercent(int percent, int maximum);
// The same for a range that does not start at 0 (the Windows API gives a minimum, a value and a maximum): the percentage of the range, and the value for a percentage.
[[nodiscard]] std::optional<int> percentOfRange(int raw, int minimum, int maximum);
[[nodiscard]] std::optional<int> rawOfPercentInRange(int percent, int minimum, int maximum);

// The screen of this system as a MonitorDevice: on Windows the first physical monitor of the main display (daemon/WindowsMonitorDevice.cpp), elsewhere NoMonitor
// (no backend yet). Every call asks the system again, so a screen that is plugged or unplugged is not left behind in a cache.
[[nodiscard]] std::unique_ptr<MonitorDevice> createMainMonitor();

// The main screen as a target of the brightness dial of the module. The module side (the pages) and the screen never call each other: this object is where
// they meet, wired by main.cpp. The dial only decides a level; the screen is written ONCE, after the dial has rested (`restMs`), so that a long turn is one slow
// write and not one per notch, and never twice with the level it already holds. The read and the write run on one thread of their own, one at a time, and the
// answer is brought back to the event loop; a write that is waiting is replaced by the newest level, so the queue cannot grow. Lifetime: the device and the
// pages must outlive this object; its destructor waits for the call that is under way.
class MonitorBrightnessLink : public QObject
{
    Q_OBJECT

public:
    MonitorBrightnessLink(PagesController &pages, MonitorDevice &device, int restMs = 500, QObject *parent = nullptr);
    ~MonitorBrightnessLink() override;

private:
    void read();
    void onChosen(int percent);
    void write();

    PagesController &m_pages;
    MonitorDevice &m_device;
    QThreadPool m_pool; // one thread: the calls of the device never overlap
    QTimer m_rest;
    int m_chosen = -1;
    int m_held = -1;
    bool m_writing = false; // a write is under way: the next one waits for it
};

} // namespace galleond
