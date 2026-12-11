// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QFileSystemWatcher>
#include <QObject>
#include <QString>
#include <QTimer>

namespace ticktock::themes
{
/// Follows one config file by its writes, beside KConfigWatcher.
///
/// KConfig sends ConfigChanged asynchronously, and `kwriteconfig6 --notify`
/// exits right after writing: with no session bus to carry it, the signal is
/// lost (tick-tock-table#99, #117). A write without --notify (an editor, a
/// sync tool) sends none. changed() comes once a write settles, and when the
/// file appears or goes; a save that replaces the file (a write and a rename)
/// is followed too, and a file that does not exist yet is waited for in the
/// nearest folder on its path that does. In a namespace: the pie engine's
/// QML plugin, loaded into the same process, has its own RcFileWatch.
class RcFileWatch : public QObject
{
    Q_OBJECT
public:
    /// @p fileName as KSharedConfig::openConfig takes it: a name in the
    /// user's config folder (XDG_CONFIG_HOME), or an absolute path.
    explicit RcFileWatch(const QString &fileName, QObject *parent = nullptr);

    QString path() const;

Q_SIGNALS:
    void changed();

private:
    void watch();

    QString m_dir;
    QString m_path;
    QFileSystemWatcher m_files;
    QTimer m_settle;
    bool m_existed = false;
    bool m_written = false;
};
} // namespace ticktock::themes
