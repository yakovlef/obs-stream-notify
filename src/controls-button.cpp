/*
 * Stream Notify
 * Copyright (C) 2026 Stream Notify contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "controls-button.hpp"

#include <obs-frontend-api.h>
#include <obs-module.h>

#include <QHBoxLayout>
#include <QIcon>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QPointer>
#include <QPushButton>

namespace stream_notify {

namespace {

QPointer<QPushButton> button;
QPointer<QPushButton> gear;

QIcon bellIcon()
{
    QPixmap pixmap(96, 96);
    pixmap.setDevicePixelRatio(4);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(obs_frontend_is_theme_dark() ? QColor("#f2f2f2") : QColor("#202020"));
    QPainterPath bell;
    bell.moveTo(12, 4);
    bell.cubicTo(8.5, 4, 6.5, 6.5, 6.5, 10);
    bell.lineTo(6.5, 13.5);
    bell.cubicTo(6.5, 15.1, 5.8, 16.5, 4.4, 17.6);
    bell.cubicTo(4.0, 18.0, 4.3, 18.5, 4.9, 18.5);
    bell.lineTo(19.1, 18.5);
    bell.cubicTo(19.7, 18.5, 20.0, 18.0, 19.6, 17.6);
    bell.cubicTo(18.2, 16.5, 17.5, 15.1, 17.5, 13.5);
    bell.lineTo(17.5, 10);
    bell.cubicTo(17.5, 6.5, 15.5, 4, 12, 4);
    painter.drawPath(bell);
    painter.drawEllipse(QPointF(12, 20), 2, 1.4);
    return QIcon(pixmap);
}

QHBoxLayout *rowOf(QWidget *widget)
{
    for (auto *parent = widget->parentWidget(); parent; parent = parent->parentWidget())
        for (auto *row : parent->findChildren<QHBoxLayout *>())
            if (row->indexOf(widget) >= 0) return row;
    return nullptr;
}

void matchGear()
{
    if (!gear) return;
    gear->ensurePolished();
    const int width = gear->maximumWidth() < QWIDGETSIZE_MAX ? gear->maximumWidth() : gear->sizeHint().width();
    button->setFixedWidth(width);
    button->setIconSize(gear->iconSize() * 1.2);
    QHBoxLayout *gearRow = rowOf(gear);
    QHBoxLayout *row = rowOf(button);
    if (gearRow && row) row->setSpacing(gearRow->spacing());
}

} // namespace

bool installControlsButton(std::function<void()> onClick)
{
    if (button) return true;
    auto *main = static_cast<QWidget *>(obs_frontend_get_main_window());
    auto *streamButton = main ? main->findChild<QPushButton *>("streamButton") : nullptr;
    QHBoxLayout *row = streamButton ? rowOf(streamButton) : nullptr;
    if (!row) {
        blog(LOG_WARNING, "[stream-notify] Start Streaming button not found, using Tools menu instead");
        return false;
    }
    button = new QPushButton(streamButton->parentWidget());
    button->setObjectName("streamNotifyBellButton");
    button->setAccessibleName(obs_module_text("Controls.Open"));
    button->setToolTip(obs_module_text("Controls.Tooltip"));
    button->setFixedWidth(36);
    button->setIconSize(QSize(20, 20));
    button->setStyleSheet("padding-left: 0; padding-right: 0;");
    QObject::connect(button, &QPushButton::clicked, button, std::move(onClick));
    row->insertWidget(row->indexOf(streamButton) + 1, button);
    gear = main->findChild<QPushButton *>("virtualCamConfigButton");
    refreshControlsButton();
    return true;
}

void refreshControlsButton()
{
    if (!button) return;
    button->setIcon(bellIcon());
    matchGear();
}

void removeControlsButton()
{
    delete button;
}

} // namespace stream_notify
