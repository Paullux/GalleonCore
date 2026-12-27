// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

#include "MonitorBrightness.h"

#include "PagesController.h"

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

MonitorBrightnessLink::MonitorBrightnessLink(PagesController &pages, MonitorDevice &device, int restMs, QObject *parent)
    : QObject(parent), m_pages(pages), m_device(device)
{
    m_pool.setMaxThreadCount(1);
    m_rest.setSingleShot(true);
    m_rest.setInterval(restMs);
    connect(&m_rest, &QTimer::timeout, this, &MonitorBrightnessLink::write);
    connect(&m_pages, &PagesController::monitorLevelWanted, this, &MonitorBrightnessLink::read);
    connect(&m_pages, &PagesController::monitorBrightnessChosen, this, &MonitorBrightnessLink::onChosen);
}

MonitorBrightnessLink::~MonitorBrightnessLink()
{
    m_pool.waitForDone(); // the call that is under way ends first; the answer it would bring back is dropped with `self`
}

void MonitorBrightnessLink::read()
{
    m_pool.start([self = QPointer<MonitorBrightnessLink>(this), &device = m_device] {
        const std::optional<int> level = device.readPercent();
        if (!self)
            return;
        QMetaObject::invokeMethod(self.data(), [self, level] {
            if (!self)
                return;
            if (level) {
                self->m_held = *level;
                self->m_pages.setMonitorLevel(*level);
            } else {
                self->m_pages.setMonitorUnanswered();
            }
        }, Qt::QueuedConnection);
    });
}

void MonitorBrightnessLink::onChosen(int percent)
{
    m_chosen = percent;
    m_rest.start(); // every notch restarts the rest
}

void MonitorBrightnessLink::write()
{
    if (m_writing) {
        m_rest.start(); // the one under way finishes first; then the newest level goes
        return;
    }
    if (m_chosen < 0 || m_chosen == m_held)
        return; // nothing to change
    m_writing = true;
    const int wanted = m_chosen;
    m_pool.start([self = QPointer<MonitorBrightnessLink>(this), &device = m_device, wanted] {
        const bool done = device.writePercent(wanted);
        if (!self)
            return;
        QMetaObject::invokeMethod(self.data(), [self, wanted, done] {
            if (!self)
                return;
            self->m_writing = false;
            if (done)
                self->m_held = wanted; // a refused write leaves what the screen holds as it was known
        }, Qt::QueuedConnection);
    });
}

} // namespace galleond
