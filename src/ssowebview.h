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

#pragma once

#include <QDialog>
#include <QHash>
#include <QNetworkCookie>
#include <QUrl>

extern "C" {
#include <openconnect.h>
}

class QTimer;
class QWebEngineProfile;
class QWebEngineView;

#if OPENCONNECT_CHECK_VER(5, 7)
/* Embedded browser used for Cisco single-sign-on-v2 (SSO) authentication.
 * It loads the login URL supplied by openconnect and reports the current
 * URI and cookies back via openconnect_webview_load_changed() until
 * openconnect tells us the SSO flow is complete. */
class SsoWebView : public QDialog {
    Q_OBJECT
public:
    SsoWebView(QWidget* parent, struct openconnect_info* vpninfo, const QUrl& url);
    ~SsoWebView() override;

private slots:
    void onLoadFinished(bool ok);
    void onCookieAdded(const QNetworkCookie& cookie);
    void onCookieRemoved(const QNetworkCookie& cookie);
    void resume();

private:
    struct openconnect_info* vpninfo;
    QWebEngineView* view;
    QWebEngineProfile* profile;
    QTimer* recheckTimer;
    QHash<QString, QNetworkCookie> cookies;
};
#endif
