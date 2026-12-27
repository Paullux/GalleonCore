// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

#include "DialActionSettingsApplier.h"

#include "DialActionSettings.h"
#include "PagesController.h"

#include <QDebug>
#include <QFileInfo>

#include <utility>

namespace galleond {

DialActionSettingsApplier::DialActionSettingsApplier(PagesController &pages, QString path, QObject *parent)
    : QObject(parent), m_pages(pages), m_path(std::move(path)), m_watcher(m_path)
{
    connect(&m_watcher, &ReplacedFileWatcher::maybeChanged, this, &DialActionSettingsApplier::onFileMaybeChanged);
    onFileMaybeChanged(); // the file as it is at the start
}

void DialActionSettingsApplier::onFileMaybeChanged()
{
    if (!QFileInfo::exists(m_path))
        return; // no file: what the dials did before it existed (a file that was removed leaves what was applied)
    QString why;
    const auto settings = readDialActionSettings(m_path, &why);
    if (!settings) {
        qWarning().noquote() << "galleond: the choices for the dials are not used:" << why;
        return;
    }
    m_pages.setDialActionSettings(*settings);
}

} // namespace galleond
