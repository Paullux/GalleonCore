// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

#include "MonitorBrightness.h"

#include "PagesController.h"

#include <QDebug>
#include <QElapsedTimer>
#include <QMetaObject>
#include <QPointer>

#include <algorithm>

namespace galleond {

std::optional<int> percentOfRaw(int raw, int maximum)
{
    if (maximum <= 0)
        return std::nullopt;
    const int clamped = std::clamp(raw, 0, maximum);
    return static_cast<int>((static_cast<long long>(clamped) * 100 + maximum / 2) / maximum);
}

std::optional<int> rawOfPercent(int percent, int maximum)
{
    if (maximum <= 0)
        return std::nullopt;
    const int clamped = std::clamp(percent, 0, 100);
    return static_cast<int>((static_cast<long long>(clamped) * maximum + 50) / 100);
}

std::optional<int> percentOfRange(int raw, int minimum, int maximum)
{
    if (maximum <= minimum)
        return std::nullopt;
    return percentOfRaw(std::clamp(raw, minimum, maximum) - minimum, maximum - minimum);
}

std::optional<int> rawOfPercentInRange(int percent, int minimum, int maximum)
{
    if (maximum <= minimum)
        return std::nullopt;
    const std::optional<int> offset = rawOfPercent(percent, maximum - minimum);
    return offset ? std::optional<int>(minimum + *offset) : std::nullopt;
}

#ifndef Q_OS_WIN
std::unique_ptr<MonitorDevice> createMainMonitor()
{
    return std::make_unique<NoMonitor>();
}
#endif

MonitorBrightnessLink::MonitorBrightnessLink(PagesController &pages, MonitorDevice &device, int intervalMs, QObject *parent)
    : QObject(parent), m_pages(pages), m_device(device), m_intervalMs(intervalMs)
{
    m_pool.setMaxThreadCount(1);
    m_next.setSingleShot(true);
    connect(&m_next, &QTimer::timeout, this, &MonitorBrightnessLink::write);
    connect(&m_pages, &PagesController::monitorLevelWanted, this, &MonitorBrightnessLink::read);
    connect(&m_pages, &PagesController::rightDialTurnDescribed, this, [this](const QString &what) { trace(QStringLiteral("right dial: ") + what); });
    connect(&m_pages, &PagesController::monitorBrightnessChosen, this, &MonitorBrightnessLink::onChosen);
}

MonitorBrightnessLink::~MonitorBrightnessLink()
{
    m_pool.waitForDone(); // the call that is under way ends first; the answer it would bring back is dropped with `self`
}

void MonitorBrightnessLink::read()
{
    trace(QStringLiteral("the dial asked for the level of the main screen: reading it"));
    m_pool.start([self = QPointer<MonitorBrightnessLink>(this), &device = m_device] {
        QElapsedTimer clock;
        clock.start();
        const std::optional<int> level = device.readPercent();
        const qint64 took = clock.elapsed();
        QString problem = device.lastProblem(); // empty when the call succeeded; asked on this thread, right after the call
        if (!level && problem.isEmpty())
            problem = QStringLiteral("backend: %1; it answered nothing and gave no step").arg(device.description());
        if (!self)
            return;
        QMetaObject::invokeMethod(self.data(), "onReadDone", Qt::QueuedConnection, Q_ARG(int, level.value_or(0)), Q_ARG(bool, level.has_value()),
                                  Q_ARG(qint64, took), Q_ARG(QString, problem));
    });
}

void MonitorBrightnessLink::onReadDone(int level, bool answered, qint64 took, const QString &problem)
{
    if (answered) {
        qInfo() << "galleond: main screen brightness read:" << level << "% in" << took << "ms";
        trace(QStringLiteral("read: %1 %% in %2 ms").arg(level).arg(took));
        m_held = level;
        m_pages.setMonitorLevel(level);
        return;
    }
    qInfo() << "galleond: the main screen does not give its brightness (no DDC/CI?): the box stays unavailable";
    trace(QStringLiteral("read: no answer in %1 ms (%2), the box stays unavailable").arg(took).arg(problem.isEmpty() ? QStringLiteral("no reason given") : problem));
    m_pages.setMonitorUnanswered();
}

void MonitorBrightnessLink::onChosen(int percent)
{
    m_chosen = percent;
    trace(QStringLiteral("the dial chose %1 %%").arg(percent));
    schedule();
}

void MonitorBrightnessLink::schedule()
{
    if (m_writing || m_next.isActive() || m_chosen < 0 || m_chosen == m_held)
        return; // under way (it schedules the next one when it ends), already planned, or nothing to change
    const qint64 wait = m_hasWritten ? std::max<qint64>(0, m_intervalMs - m_sinceWrite.elapsed()) : 0;
    m_next.start(static_cast<int>(wait)); // the first write goes at once; the next ones keep the interval
}

void MonitorBrightnessLink::write()
{
    if (m_writing || m_chosen < 0 || m_chosen == m_held)
        return; // nothing to change
    m_writing = true;
    m_hasWritten = true;
    m_sinceWrite.start();
    const int wanted = m_chosen;
    m_pool.start([self = QPointer<MonitorBrightnessLink>(this), &device = m_device, wanted] {
        QElapsedTimer clock;
        clock.start();
        const bool done = device.writePercent(wanted);
        const qint64 took = clock.elapsed();
        const QString problem = device.lastProblem(); // empty when the call succeeded; asked on this thread, right after the call
        if (!self)
            return;
        QMetaObject::invokeMethod(self.data(), "onWriteDone", Qt::QueuedConnection, Q_ARG(int, wanted), Q_ARG(bool, done), Q_ARG(qint64, took),
                                  Q_ARG(QString, problem));
    });
}

void MonitorBrightnessLink::onWriteDone(int wanted, bool done, qint64 took, const QString &problem)
{
    if (done) {
        qInfo() << "galleond: main screen brightness written:" << wanted << "% in" << took << "ms";
        trace(QStringLiteral("write: %1 %% accepted in %2 ms").arg(wanted).arg(took));
    } else {
        qWarning() << "galleond: the main screen refused the brightness" << wanted << "% (" << took << "ms)";
        trace(QStringLiteral("write: %1 %% REFUSED in %2 ms (%3)").arg(wanted).arg(took).arg(problem.isEmpty() ? QStringLiteral("no reason given") : problem));
    }
    m_writing = false;
    if (done) {
        m_held = wanted;
        schedule(); // the dial may have moved on meanwhile: the newest level goes next, after the interval
    } // a refused write leaves what the screen holds as it was known, and is not repeated until the dial moves again
}

} // namespace galleond
