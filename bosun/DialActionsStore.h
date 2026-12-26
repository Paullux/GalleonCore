// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <DialActionSettings.h>

#include <QObject>
#include <QString>

namespace bosun {

// What the two dials do when turned without a press, as the settings window holds it: the four choices of the "Actions without a press" section.
// Read from dial-actions.json when the window starts (a missing or invalid file gives "the volume, no brightness", as before the file existed) and
// written back after every change, atomically. Bosun never opens the module: the file is the only way, and nothing reads it yet. An empty path (a
// preview run) keeps the choices in memory and writes nothing.
class DialActionsStore : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool volume READ volume NOTIFY changed)
    Q_PROPERTY(bool monitor READ monitor NOTIFY changed)
    Q_PROPERTY(bool module READ module NOTIFY changed)
    Q_PROPERTY(bool rgb READ rgb NOTIFY changed)

public:
    explicit DialActionsStore(QString path = {}, QObject *parent = nullptr);

    [[nodiscard]] bool volume() const { return m_settings.volume; }
    [[nodiscard]] bool monitor() const { return m_settings.monitor; }
    [[nodiscard]] bool module() const { return m_settings.module; }
    [[nodiscard]] bool rgb() const { return m_settings.rgb; }

    // Each returns "" when done, else why not (the choices in memory are kept even if the file could not be written, as the window follows them).
    Q_INVOKABLE [[nodiscard]] QString setVolume(bool on);
    Q_INVOKABLE [[nodiscard]] QString setMonitor(bool on);
    Q_INVOKABLE [[nodiscard]] QString setModule(bool on);
    Q_INVOKABLE [[nodiscard]] QString setRgb(bool on);

Q_SIGNALS:
    void changed();

private:
    [[nodiscard]] QString commit(const galleond::DialActionSettings &next);

    QString m_path;
    galleond::DialActionSettings m_settings;
};

} // namespace bosun
