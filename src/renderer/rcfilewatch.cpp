// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "rcfilewatch.h"

#include <QFileInfo>
#include <QStandardPaths>

namespace ticktock::themes
{

RcFileWatch::RcFileWatch(const QString &fileName, QObject *parent)
    : QObject(parent)
{
    const QFileInfo info(fileName);
    m_path = info.isAbsolute() ? fileName : QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + u'/' + fileName;
    m_dir = QFileInfo(m_path).absolutePath();
    m_settle.setSingleShot(true);
    m_settle.setInterval(100); // a save is a write and a rename
    m_existed = QFileInfo::exists(m_path);
    connect(&m_settle, &QTimer::timeout, this, [this] {
        // A folder changes for every file in it: only the file's own writes,
        // and its coming or going, are a change.
        const bool exists = QFileInfo::exists(m_path);
        const bool change = m_written || exists != m_existed;
        m_written = false;
        m_existed = exists;
        watch();
        if (change)
            Q_EMIT changed();
    });
    connect(&m_files, &QFileSystemWatcher::fileChanged, this, [this] {
        m_written = true;
        m_settle.start();
    });
    connect(&m_files, &QFileSystemWatcher::directoryChanged, &m_settle, qOverload<>(&QTimer::start));
    watch();
}

QString RcFileWatch::path() const
{
    return m_path;
}

void RcFileWatch::watch()
{
    // A save replaces the file, which drops a watch on it: watch it again.
    // Until it exists, watch the nearest folder on its way that does (the
    // config folder itself may not exist yet).
    if (QFileInfo::exists(m_path)) {
        if (!m_files.directories().isEmpty())
            m_files.removePaths(m_files.directories());
        if (!m_files.files().contains(m_path))
            m_files.addPath(m_path);
        return;
    }
    QString dir = m_dir;
    while (!QFileInfo::exists(dir)) {
        const QString up = QFileInfo(dir).absolutePath();
        if (up == dir)
            return;
        dir = up;
    }
    if (!m_files.directories().contains(dir))
        m_files.addPath(dir);
}
} // namespace ticktock::themes
