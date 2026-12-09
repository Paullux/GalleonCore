// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <ModuleViewState.h>
#include <ReplacedFileWatcher.h>

#include <QObject>
#include <QString>
#include <QTimer>

#include <functional>
#include <memory>
#include <optional>

namespace bosun {

// What the module shows now, read from module-view.json (ModuleViewState.h, written by galleond): the page on the keys, the theme it belongs to and the kind of picture. READ ONLY: this
// window never talks to the module, and it only uses this to draw its thumbnail of the module as the module is. A file that does not parse, or one that is older than a minute
// (galleond stopped), counts as "not known" and the window falls back on the last theme it looked at. Nothing about keys or dials is in it, and nothing is kept: one value.
// Ownership: the QML window holds it for its whole life; the timer only re-reads the clock, so a state that grows old is dropped, and stops with it.
class ModuleViewStore : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool known READ known NOTIFY changed)   // a current state is there
    Q_PROPERTY(QString page READ page NOTIFY changed)  // "" when not known
    Q_PROPERTY(QString theme READ theme NOTIFY changed)
    Q_PROPERTY(QString mode READ mode NOTIFY changed)  // "pages", "gaming", "screensaver" or "night"; "" when not known

public:
    using Clock = std::function<qint64()>; // seconds since 1970
    explicit ModuleViewStore(const QString &path = QString(), Clock clock = {}, QObject *parent = nullptr);

    [[nodiscard]] bool known() const { return m_current.has_value(); }
    [[nodiscard]] QString page() const { return m_current ? m_current->page : QString(); }
    [[nodiscard]] QString theme() const { return m_current ? m_current->theme : QString(); }
    [[nodiscard]] QString mode() const { return m_current ? m_current->mode : QString(); }

    // Reads the file and the clock now; public for the tests.
    void refresh();

Q_SIGNALS:
    void changed();

private:
    QString m_path;
    Clock m_clock;
    std::unique_ptr<galleond::ReplacedFileWatcher> m_watcher; // none without a file: it would watch the current folder
    QTimer m_age;
    std::optional<galleond::ModuleView> m_current;
};

} // namespace bosun
