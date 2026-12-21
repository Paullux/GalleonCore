// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

#include "KeyboardOnlyStore.h"

#include <DaemonMode.h>

#include <utility>

namespace bosun {

KeyboardOnlyStore::KeyboardOnlyStore(QString path, QObject *parent) : QObject(parent), m_path(std::move(path))
{
    if (m_path.isEmpty())
        return;
    m_keyboardOnly = galleond::readKeyboardOnly(m_path).value_or(false);
}

QString KeyboardOnlyStore::setKeyboardOnly(bool keyboardOnly)
{
    if (keyboardOnly == m_keyboardOnly)
        return {};
    m_keyboardOnly = keyboardOnly;
    Q_EMIT changed();
    if (m_path.isEmpty())
        return {};
    return galleond::writeKeyboardOnly(m_path, keyboardOnly) ? QString() : tr("The choice could not be saved.");
}

} // namespace bosun
