// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QObject>
#include <QString>
#include <QElapsedTimer>
#include <QThreadPool>
#include <QTimer>

#include <functional>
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
    // Why the last call did not succeed, for the record of diagnostics only (the step that failed and the system's error code); empty when it did. Called right
    // after the call, on the same thread.
    [[nodiscard]] virtual QString lastProblem() const { return {}; }
    // Which backend this is, for the record of diagnostics (it is the first line the link writes).
    [[nodiscard]] virtual QString description() const = 0;
};

// No platform backend: the screen never answers, so the box stays unavailable and nothing is ever written. What galleond uses where no backend is built.
class NoMonitor final : public MonitorDevice
{
public:
    [[nodiscard]] std::optional<int> readPercent() override { return std::nullopt; }
    [[nodiscard]] bool writePercent(int /*percent*/) override { return false; }
    [[nodiscard]] QString description() const override { return QStringLiteral("none (no backend on this system)"); }
};

// DDC/CI gives a value and a maximum of the screen's own (VCP 0x10 reports "current" and "maximum", often 100, not always). These are the two conversions:
// pure, rounded to the nearest, and clamped; a maximum that is not above 0 is not a screen that answered, so there is no level.
[[nodiscard]] std::optional<int> percentOfRaw(int raw, int maximum);
[[nodiscard]] std::optional<int> rawOfPercent(int percent, int maximum);
// The same for a range that does not start at 0 (the Windows API gives a minimum, a value and a maximum): the percentage of the range, and the value for a percentage.
[[nodiscard]] std::optional<int> percentOfRange(int raw, int minimum, int maximum);
[[nodiscard]] std::optional<int> rawOfPercentInRange(int percent, int minimum, int maximum);

// The screen of this system as a MonitorDevice: on Windows the first physical monitor of the main display (daemon/WindowsMonitorDevice.cpp), on Linux the screen
// brightness service of KDE Plasma (daemon/KdeMonitorDevice.cpp; without Plasma it never answers). Every call asks the system again, so a screen that is plugged or
// unplugged is not left behind in a cache (on Linux, which screen is the main one is taken when the device is made).
[[nodiscard]] std::unique_ptr<MonitorDevice> createMainMonitor();

// The main screen as a target of the brightness dial of the module. The module side (the pages) and the screen never call each other: this object is where
// they meet, wired by main.cpp. The dial only decides a level; the screen follows it with a BOUNDED rate (the owner's screen takes about 61 ms to write, measured
// with --measure-monitor-write): the first level is written at once, the next ones at most once every `intervalMs`, always with the newest level (the ones in
// between are dropped, so a fast turn is a few writes and not one per notch), and the last level is always written. Never twice with the level the screen already
// holds; a refused write is not repeated until the dial moves again. The read and the write run on one thread of their own, one at a time, and the answer is
// brought back to the event loop. Lifetime: the device and the pages must outlive this object; its destructor waits for the call that is under way.
class MonitorBrightnessLink : public QObject
{
    Q_OBJECT

public:
    MonitorBrightnessLink(PagesController &pages, MonitorDevice &device, int intervalMs = 120, QObject *parent = nullptr);
    ~MonitorBrightnessLink() override;

    // A line of record for the owner's diagnostics (levels and durations only, never a key press); main.cpp gives it where the file is. Called on the event loop.
    void setTrace(std::function<void(const QString &)> trace)
    {
        m_trace = std::move(trace);
        this->trace(QStringLiteral("main screen backend: %1").arg(m_device.description())); // the first line of the record
    }

private Q_SLOTS:
    // The answers of the calls to the screen, brought back to the event loop (queued, from the thread of the link; dropped if the link is gone).
    void onReadDone(int level, bool answered, qint64 took, const QString &problem);
    void onWriteDone(int wanted, bool done, qint64 took, const QString &problem);

private:
    void read();
    void trace(const QString &line) const
    {
        if (m_trace)
            m_trace(line);
    }
    void onChosen(int percent);
    void schedule();
    void write();

    PagesController &m_pages;
    MonitorDevice &m_device;
    QThreadPool m_pool; // one thread: the calls of the device never overlap
    QTimer m_next; // when the next write may start
    QElapsedTimer m_sinceWrite;
    int m_intervalMs;
    bool m_hasWritten = false;
    int m_chosen = -1;
    int m_held = -1;
    std::function<void(const QString &)> m_trace;
    bool m_writing = false; // a write is under way: the next one waits for it
};

} // namespace galleond
