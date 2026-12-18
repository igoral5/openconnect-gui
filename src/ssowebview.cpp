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

#include "ssowebview.h"
#include "logger.h"

#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>
#include <QWebEngineCookieStore>
#include <QWebEnginePage>
#include <QWebEngineProfile>
#include <QWebEngineView>

#include <cerrno>

#if OPENCONNECT_CHECK_VER(5, 7)

static QString cookieKey(const QNetworkCookie& cookie)
{
    return cookie.domain() + QLatin1Char('|')
        + QString::fromLatin1(cookie.name());
}

SsoWebView::SsoWebView(QWidget* parent, struct openconnect_info* vpninfo, const QUrl& url)
    : QDialog(parent)
    , vpninfo(vpninfo)
{
    setWindowTitle(tr("SSO Login"));
    resize(1000, 800);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    profile = new QWebEngineProfile(this);
    view = new QWebEngineView(this);
    view->setPage(new QWebEnginePage(profile, view));
    layout->addWidget(view);

    recheckTimer = new QTimer(this);
    recheckTimer->setSingleShot(true);
    recheckTimer->setInterval(500);
    connect(recheckTimer, &QTimer::timeout, this, &SsoWebView::resume);

    QWebEngineCookieStore* store = profile->cookieStore();
    connect(store, &QWebEngineCookieStore::cookieAdded, this, &SsoWebView::onCookieAdded);
    connect(store, &QWebEngineCookieStore::cookieRemoved, this, &SsoWebView::onCookieRemoved);
    store->loadAllCookies();

    connect(view, &QWebEngineView::loadFinished, this, &SsoWebView::onLoadFinished);

    view->setUrl(url);
}

SsoWebView::~SsoWebView()
{
    /* Destroy the page/view before the profile, otherwise QtWebEngine
       complains that the profile is released while a page still exists. */
    delete view;
    delete profile;
}

void SsoWebView::onCookieAdded(const QNetworkCookie& cookie)
{
    cookies.insert(cookieKey(cookie), cookie);
}

void SsoWebView::onCookieRemoved(const QNetworkCookie& cookie)
{
    cookies.remove(cookieKey(cookie));
}

void SsoWebView::onLoadFinished(bool ok)
{
    Logger::instance().addMessage(tr("SSO page loaded: ") + view->url().toString()
        + (ok ? QString() : tr(" (failed)")));
    resume();
}

void SsoWebView::resume()
{
    const QByteArray uri = view->url().toString().toUtf8();

    QList<QByteArray> raw;
    raw.reserve(cookies.size() * 2);
    for (auto it = cookies.cbegin(); it != cookies.cend(); ++it) {
        raw.append(it.value().name());
        raw.append(it.value().value());
    }

    QVector<const char*> list;
    list.reserve(raw.size() + 1);
    for (const QByteArray& item : raw) {
        list.append(item.constData());
    }
    list.append(nullptr);

    struct oc_webview_result result = {};
    result.uri = uri.constData();
    result.cookies = list.data();

    const int ret = openconnect_webview_load_changed(vpninfo, &result);
    if (ret == 0) {
        recheckTimer->stop();
        accept();
        return;
    }

    if (ret == -EAGAIN) {
        /* Cookies may arrive slightly later than loadFinished; re-check. */
        if (!recheckTimer->isActive()) {
            recheckTimer->start();
        }
        return;
    }

    recheckTimer->stop();
    Logger::instance().addMessage(tr("SSO authentication failed (error %1)").arg(ret));
    reject();
}

#endif /* OPENCONNECT_CHECK_VER(5, 7) */
