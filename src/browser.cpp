/*
 * Copyright (C) 2026 OpenConnect-GUI Team
 *
 * This file is part of openconnect-gui.
 *
 * openconnect-gui is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include "browser.h"

#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QHash>
#include <QProcess>
#include <QStandardPaths>
#include <QStringList>

#ifndef _WIN32
#include <pwd.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#endif

namespace {

#ifndef _WIN32
bool readFile(const QString& path, QByteArray& out)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        return false;
    }
    out = f.readAll();
    return true;
}

void parseEnvironment(const QByteArray& data, QHash<QString, QString>& env)
{
    for (const QByteArray& item : data.split('\0')) {
        const int eq = item.indexOf('=');
        if (eq <= 0) {
            continue;
        }
        const QString key = QString::fromLocal8Bit(item.left(eq));
        if (!env.contains(key)) {
            env.insert(key, QString::fromLocal8Bit(item.mid(eq + 1)));
        }
    }
}

uid_t detectSessionUid()
{
    const QByteArray sudoUid = qgetenv("SUDO_UID");
    if (!sudoUid.isEmpty()) {
        bool ok = false;
        const uid_t uid = static_cast<uid_t>(sudoUid.toUInt(&ok));
        if (ok && uid != 0) {
            return uid;
        }
    }

    const QByteArray sudoUser = qgetenv("SUDO_USER");
    if (!sudoUser.isEmpty()) {
        const struct passwd* pw = getpwnam(sudoUser.constData());
        if (pw != nullptr && pw->pw_uid != 0) {
            return pw->pw_uid;
        }
    }

    /* Owner of the X11/XWayland display socket */
    const QString display = QString::fromLocal8Bit(qgetenv("DISPLAY"));
    const int colon = display.lastIndexOf(QLatin1Char(':'));
    if (colon != -1) {
        QString numStr = display.mid(colon + 1);
        const int dot = numStr.indexOf(QLatin1Char('.'));
        if (dot != -1) {
            numStr.truncate(dot);
        }
        bool ok = false;
        const int num = numStr.toInt(&ok);
        if (ok) {
            struct stat st;
            const QByteArray sock = QStringLiteral("/tmp/.X11-unix/X%1").arg(num).toLocal8Bit();
            if (stat(sock.constData(), &st) == 0 && st.st_uid != 0) {
                return st.st_uid;
            }
        }
    }

    /* Fallback: runtime directory of a user with a graphical session */
    QDir runUser(QStringLiteral("/run/user"));
    const QStringList entries = runUser.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QString& name : entries) {
        const QString path = runUser.filePath(name);
        struct stat st;
        if (stat(path.toLocal8Bit().constData(), &st) != 0 || st.st_uid == 0) {
            continue;
        }
        QDir dir(path);
        if (!dir.entryList({ QStringLiteral("wayland-*"), QStringLiteral("xauth_*") },
                    QDir::AllEntries | QDir::System | QDir::NoDotAndDotDot)
                .isEmpty()) {
            return st.st_uid;
        }
    }

    return 0;
}

void collectSessionEnvironment(uid_t uid, QHash<QString, QString>& env)
{
    static const QStringList wanted = {
        QStringLiteral("DISPLAY"),
        QStringLiteral("WAYLAND_DISPLAY"),
        QStringLiteral("XDG_RUNTIME_DIR"),
        QStringLiteral("DBUS_SESSION_BUS_ADDRESS"),
        QStringLiteral("XAUTHORITY"),
        QStringLiteral("XDG_CURRENT_DESKTOP"),
        QStringLiteral("KDE_FULL_SESSION"),
        QStringLiteral("XDG_SESSION_TYPE")
    };

    QDir proc(QStringLiteral("/proc"));
    const QStringList pids = proc.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QString& pid : pids) {
        bool ok = false;
        pid.toInt(&ok);
        if (!ok) {
            continue;
        }
        const QString procPath = QStringLiteral("/proc/") + pid;
        struct stat st;
        if (stat(procPath.toLocal8Bit().constData(), &st) != 0 || st.st_uid != uid) {
            continue;
        }

        QByteArray data;
        if (!readFile(procPath + QStringLiteral("/environ"), data)) {
            continue;
        }

        QHash<QString, QString> penv;
        parseEnvironment(data, penv);
        for (const QString& key : wanted) {
            if (!env.contains(key) && penv.contains(key)) {
                env.insert(key, penv.value(key));
            }
        }
    }
}
#endif

} // namespace

bool openUrlInBrowser(const QUrl& url)
{
#ifndef _WIN32
    if (geteuid() == 0) {
        const uid_t uid = detectSessionUid();
        if (uid != 0) {
            const struct passwd* pw = getpwuid(uid);
            if (pw != nullptr) {
                QHash<QString, QString> env;
                collectSessionEnvironment(uid, env);

                const QString home = QString::fromLocal8Bit(pw->pw_dir);
                const QString userName = QString::fromLocal8Bit(pw->pw_name);
                env.insert(QStringLiteral("HOME"), home);
                env.insert(QStringLiteral("USER"), userName);
                env.insert(QStringLiteral("LOGNAME"), userName);

                if (!env.contains(QStringLiteral("XDG_RUNTIME_DIR"))) {
                    const QString runtimeDir = QStringLiteral("/run/user/%1").arg(uid);
                    if (QDir(runtimeDir).exists()) {
                        env.insert(QStringLiteral("XDG_RUNTIME_DIR"), runtimeDir);
                    }
                }

                const QString runtimeDir = env.value(QStringLiteral("XDG_RUNTIME_DIR"));
                if (!runtimeDir.isEmpty()) {
                    QDir dir(runtimeDir);
                    if (!env.contains(QStringLiteral("XAUTHORITY"))) {
                        const QStringList xauth = dir.entryList({ QStringLiteral("xauth_*") },
                            QDir::Files | QDir::NoDotAndDotDot);
                        if (!xauth.isEmpty()) {
                            env.insert(QStringLiteral("XAUTHORITY"), dir.filePath(xauth.first()));
                        }
                    }
                    if (!env.contains(QStringLiteral("WAYLAND_DISPLAY"))) {
                        const QStringList sockets = dir.entryList(
                            { QStringLiteral("wayland-*") },
                            QDir::AllEntries | QDir::System | QDir::NoDotAndDotDot);
                        for (const QString& socket : sockets) {
                            if (!socket.endsWith(QLatin1String(".lock"))) {
                                env.insert(QStringLiteral("WAYLAND_DISPLAY"), socket);
                                break;
                            }
                        }
                    }
                }

                if (!env.contains(QStringLiteral("DISPLAY"))) {
                    const QString display = QString::fromLocal8Bit(qgetenv("DISPLAY"));
                    if (!display.isEmpty()) {
                        env.insert(QStringLiteral("DISPLAY"), display);
                    }
                }

                QStringList args;
                args << QStringLiteral("-u") << userName
                     << QStringLiteral("--") << QStringLiteral("/usr/bin/env");
                for (auto it = env.cbegin(); it != env.cend(); ++it) {
                    if (!it.key().isEmpty() && !it.value().isEmpty()) {
                        args << (it.key() + QLatin1Char('=') + it.value());
                    }
                }
                /* gio open avoids KDE/KIO/kfmclient issues (e.g. on OpenRC
                   systems without systemd) that xdg-open hits in KDE sessions. */
                const QString gio = QStandardPaths::findExecutable(QStringLiteral("gio"));
                if (!gio.isEmpty()) {
                    args << gio << QStringLiteral("open") << url.toString();
                } else {
                    args << QStringLiteral("/usr/bin/xdg-open") << url.toString();
                }

                QString runuser = QStandardPaths::findExecutable(QStringLiteral("runuser"));
                if (runuser.isEmpty()) {
                    runuser = QStringLiteral("/usr/bin/runuser");
                }

                if (QProcess::startDetached(runuser, args, home)) {
                    return true;
                }
            }
        }
    }
#endif

    return QDesktopServices::openUrl(url);
}
