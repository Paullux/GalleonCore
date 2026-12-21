// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QObject>
#include <QString>

namespace bosun {

// The choice "keyboard only: do not use the Stream Deck module", as the settings window holds it: OFF unless the person made it. Read from
// keyboard-only.json when the window starts (a missing or invalid file means off) and written back at each change, atomically; galleond reads the file
// when it starts, so the choice takes effect the next time galleond starts. This window never opens the module or the keyboard: the file is the only
// way, and while the choice is on the window hides the tabs that are only about the module. An empty path (a preview run) keeps the choice in memory
// and writes nothing.
class KeyboardOnlyStore : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool keyboardOnly READ keyboardOnly NOTIFY changed)

public:
    explicit KeyboardOnlyStore(QString path = {}, QObject *parent = nullptr);

    [[nodiscard]] bool keyboardOnly() const { return m_keyboardOnly; }

    // "" when done, else why not (the choice in memory is kept even if the file could not be written).
    Q_INVOKABLE [[nodiscard]] QString setKeyboardOnly(bool keyboardOnly);

Q_SIGNALS:
    void changed();

private:
    QString m_path;
    bool m_keyboardOnly = false;
};

} // namespace bosun
