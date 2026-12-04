/*
 * Stream Notify
 * Copyright (C) 2026 Stream Notify contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

#include "notifier.hpp"

#include <QObject>
#include <QSet>

#include <functional>

class QNetworkAccessManager;
class QNetworkReply;

namespace stream_notify {

class TelegramNotifier final : public Notifier {
public:
    TelegramNotifier(QNetworkAccessManager &network, QString token, QString chat);
    void verify(Callback done) override;
    void publish(const Post &post, Callback done) override;
    void edit(qint64 messageId, const Post &post, Callback done) override;
    void remove(qint64 messageId, Callback done) override;

private:
    using RequestFactory = std::function<QNetworkReply *(bool retry)>;

    void call(const QString &method, const QByteArray &body, Callback done);
    void sendPhoto(const Post &post, Callback done);
    void send(const QString &method, RequestFactory start, Callback done, int attempt = 1);

    QNetworkAccessManager &network;
    QString token;
    QString chat;
    QSet<qint64> photoMessages;
    QObject context;
};

} // namespace stream_notify
