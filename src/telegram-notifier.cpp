/*
 * Stream Notify
 * Copyright (C) 2026 Stream Notify contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "telegram-notifier.hpp"
#include "telegram-api.hpp"

#include <QHttpMultiPart>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTimer>

#include <obs-module.h>

#include <utility>

namespace stream_notify {

TelegramNotifier::TelegramNotifier(QNetworkAccessManager &network, QString token, QString chat)
    : network(network), token(std::move(token)), chat(std::move(chat))
{
}

void TelegramNotifier::verify(Callback done)
{
    call("getMe", {}, std::move(done));
}

void TelegramNotifier::publish(const Post &post, Callback done)
{
    if (!post.image.isEmpty()) {
        sendPhoto(post, std::move(done));
        return;
    }
    call("sendMessage", telegram::sendMessageBody(chat, post), std::move(done));
}

void TelegramNotifier::edit(qint64 messageId, const Post &post, Callback done)
{
    if (photoMessages.contains(messageId))
        call("editMessageCaption", telegram::editCaptionBody(chat, messageId, post), std::move(done));
    else
        call("editMessageText", telegram::editMessageBody(chat, messageId, post), std::move(done));
}

void TelegramNotifier::remove(qint64 messageId, Callback done)
{
    call("deleteMessage", telegram::deleteMessageBody(chat, messageId), std::move(done));
}

namespace {

constexpr int textTimeoutMs = 10000;
constexpr int photoTimeoutMs = 30000;

// A retry starts on a fresh connection over HTTP/1.1: a pooled connection that a
// router dropped silently, or a stuck HTTP/2 session, would otherwise hang again.
void prepare(QNetworkRequest &request, bool retry, int timeoutMs)
{
    request.setTransferTimeout(timeoutMs);
    if (retry) request.setAttribute(QNetworkRequest::Http2AllowedAttribute, false);
}

} // namespace

void TelegramNotifier::call(const QString &method, const QByteArray &body, Callback done)
{
    send(
        method,
        [this, method, body](bool retry) {
            QNetworkRequest request(telegram::endpoint(token, method));
            request.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");
            prepare(request, retry, textTimeoutMs);
            return network.post(request, body);
        },
        std::move(done));
}

void TelegramNotifier::sendPhoto(const Post &post, Callback done)
{
    const auto fields = telegram::messageFields(chat, post, "caption", telegram::captionLimit).queryItems(QUrl::FullyDecoded);
    const QByteArray image = post.image;
    auto start = [this, fields, image](bool retry) {
        auto *multipart = new QHttpMultiPart(QHttpMultiPart::FormDataType);
        for (const auto &[name, value] : fields) {
            QHttpPart part;
            part.setHeader(QNetworkRequest::ContentDispositionHeader, "form-data; name=\"" + name.toUtf8() + "\"");
            part.setBody(value.toUtf8());
            multipart->append(part);
        }
        QHttpPart photo;
        photo.setHeader(QNetworkRequest::ContentDispositionHeader, "form-data; name=\"photo\"; filename=\"image\"");
        photo.setBody(image);
        multipart->append(photo);

        QNetworkRequest request(telegram::endpoint(token, "sendPhoto"));
        prepare(request, retry, photoTimeoutMs);
        auto *reply = network.post(request, multipart);
        multipart->setParent(reply);
        return reply;
    };
    send("sendPhoto", std::move(start), [this, done = std::move(done)](qint64 id, const QString &error) {
        if (error.isEmpty()) photoMessages.insert(id);
        done(id, error);
    });
}

void TelegramNotifier::send(const QString &method, RequestFactory start, Callback done, int attempt)
{
    if (attempt > 1) network.clearConnectionCache();
    QNetworkReply *reply = start(attempt > 1);
    QObject::connect(reply, &QNetworkReply::finished, &context,
                     [this, reply, method, attempt, start = std::move(start), done = std::move(done)]() mutable {
                         reply->deleteLater();
                         const bool networkError = reply->error() != QNetworkReply::NoError;
                         const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
                         const QJsonObject json =
                             QJsonDocument::fromJson(reply->isOpen() ? reply->readAll() : QByteArray()).object();
                         if (json.value("ok").toBool()) {
                             if (attempt > 1)
                                 blog(LOG_INFO, "[stream-notify] Telegram %s succeeded on attempt %d",
                                      method.toUtf8().constData(), attempt);
                             done(json.value("result").toObject().value("message_id").toInteger(), {});
                             return;
                         }
                         QString error = json.value("description").toString(reply->errorString());
                         if (error.isEmpty()) error = QStringLiteral("unknown error");
                         error = telegram::hideToken(error, token);

                         const int retryAfter = json.value("parameters").toObject().value("retry_after").toInt();
                         const int delay = telegram::retryDelay(attempt, status, networkError, retryAfter);
                         if (delay < 0) {
                             done(0, error);
                             return;
                         }
                         blog(LOG_WARNING, "[stream-notify] Telegram %s attempt %d failed (%s), retrying in %d s",
                              method.toUtf8().constData(), attempt, error.toUtf8().constData(), delay / 1000);
                         QTimer::singleShot(delay, &context,
                                            [this, method, attempt, start = std::move(start), done = std::move(done)] {
                                                send(method, start, done, attempt + 1);
                                            });
                     });
}

} // namespace stream_notify
