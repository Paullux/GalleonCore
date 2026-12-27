// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

#include "ModuleBrightness.h"

#include <galleon/StreamDeck.h>

#include <QDebug>

#include <algorithm>

namespace galleond {

ModuleBrightness::ModuleBrightness(galleon::StreamDeck *deck, QObject *parent) : QObject(parent), m_deck(deck) {}

bool ModuleBrightness::set(int percent)
{
    m_level = std::clamp(percent, 0, 100);
    m_chosen = true;
    const bool sent = send();
    Q_EMIT levelChosen(m_level);
    return sent;
}

void ModuleBrightness::reapply()
{
    if (m_chosen)
        static_cast<void>(send());
}

bool ModuleBrightness::send()
{
    if (m_night || !m_deck || !m_deck->isOpen())
        return true; // nothing to send now: reapply() does it when the module is open and it is day
    if (!m_deck->setBrightness(m_level)) {
        qWarning() << "galleond: could not set the brightness of the module to" << m_level << "%";
        return false;
    }
    qInfo() << "galleond: brightness of the module set to" << m_level << "%";
    return true;
}

} // namespace galleond
