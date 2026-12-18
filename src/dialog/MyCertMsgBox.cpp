/*
 * Copyright (C) 2014 Red Hat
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

#include "MyCertMsgBox.h"

#include <QPushButton>

MyCertMsgBox::MyCertMsgBox(QWidget* w, QString t1, QString t2, QString oktxt, QString details)
    : w(w)
    , t1(t1)
    , t2(t2)
    , oktxt(oktxt)
    , details(details)
{
    mutex.lock();
    this->moveToThread(QApplication::instance()->thread());
}

MyCertMsgBox::~MyCertMsgBox()
{
    mutex.tryLock();
    mutex.unlock();
}

void MyCertMsgBox::show()
{
    QCoreApplication::postEvent(this, new QEvent(QEvent::User));
}

bool MyCertMsgBox::event(QEvent* ev)
{
    res = false;
    if (ev->type() == QEvent::User) {
        QMessageBox* msgBox = new QMessageBox(w);

        msgBox->setText(t1);
        msgBox->setInformativeText(t2);
        QPushButton* okButton = msgBox->addButton(oktxt, QMessageBox::AcceptRole);
        QPushButton* cancelButton = msgBox->addButton(QMessageBox::Cancel);
        msgBox->setDefaultButton(cancelButton);
        msgBox->setDetailedText(details);

        msgBox->exec();
        res = (msgBox->clickedButton() == okButton);

        delete msgBox;
        mutex.unlock();
    }
    return res;
}

bool MyCertMsgBox::result()
{
    mutex.lock();
    mutex.unlock();
    return res;
}
