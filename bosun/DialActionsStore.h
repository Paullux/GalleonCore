// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <DialActionSettings.h>

#include <QObject>
#include <QString>

namespace bosun {

// What the two dials do when turned without a press, as the settings window holds it: the choices of the "Actions without a press" section.
// Read from dial-actions.json when the window starts (a missing or invalid file gives "the volume, the seek of the media", as before the file existed)
// and written back after every change, atomically. Bosun never opens the module: the file, which galleond reads, is the only way. An empty path (a
// preview run) keeps the choices in memory and writes nothing.
class DialActionsStore : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool volume READ volume NOTIFY changed)
    Q_PROPERTY(bool rightBrightness READ rightBrightness NOTIFY changed) // the right dial changes the brightness (true) or scrolls the media (false)
    Q_PROPERTY(bool monitor READ monitor NOTIFY changed)
    Q_PROPERTY(bool module READ module NOTIFY changed)
    Q_PROPERTY(bool rgb READ rgb NOTIFY changed)
    Q_PROPERTY(QString summary READ summary NOTIFY changed) // what the two dials do now, one line each, in the language of the window

public:
    explicit DialActionsStore(QString path = {}, QObject *parent = nullptr);

    [[nodiscard]] bool volume() const { return m_settings.volume; }
    [[nodiscard]] bool rightBrightness() const { return m_settings.right == galleond::RightDialMode::Brightness; }
    [[nodiscard]] bool monitor() const { return m_settings.monitor; }
    [[nodiscard]] bool module() const { return m_settings.module; }
    [[nodiscard]] bool rgb() const { return m_settings.rgb; }
    [[nodiscard]] QString summary() const;

    // Each returns "" when done, else why not (the choices in memory are kept even if the file could not be written, as the window follows them).
    Q_INVOKABLE [[nodiscard]] QString setVolume(bool on);
    // The mode of the right dial: one or the other, never both.
    Q_INVOKABLE [[nodiscard]] QString setRightBrightness(bool brightness);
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
