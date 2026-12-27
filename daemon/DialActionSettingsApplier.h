// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "ReplacedFileWatcher.h"

#include <QObject>
#include <QString>

namespace galleond {

class PagesController;

// Applies dial-actions.json (DialActionSettings.h) to the dials: read at the start and whenever the file changes, like dial-rings.json
// (RingSettingsApplier). What comes of the file is untrusted:
//  - no file (or one that never was good) means what the dials did before it existed: the volume on the left dial;
//  - a file that becomes invalid is IGNORED and what is applied stays (a half-written or damaged file must not change what a dial does), and the
//    reason is logged (never the content).
// The file carries nothing about key presses.
class DialActionSettingsApplier : public QObject
{
    Q_OBJECT

public:
    DialActionSettingsApplier(PagesController &pages, QString path, QObject *parent = nullptr);

public Q_SLOTS:
    // The folder or the file changed (or a test says so): read the file again.
    void onFileMaybeChanged();

private:
    PagesController &m_pages;
    QString m_path;
    ReplacedFileWatcher m_watcher;
};

} // namespace galleond
