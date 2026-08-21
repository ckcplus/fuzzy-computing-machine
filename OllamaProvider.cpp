#include "OllamaProvider.h"
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QUrl>

OllamaProvider::OllamaProvider(QObject *parent)
    : ILLMProvider(parent)
    , m_nam(new QNetworkAccessManager(this))
{
}

void OllamaProvider::chat(const QJsonArray &messages, const QJsonObject &tools)
{
    if (m_reply) {
        QNetworkReply *old = m_reply;
        m_reply = nullptr;
        disconnect(old, nullptr, this, nullptr);
        old->abort();
        old->deleteLater();
    }
    m_buffer.clear();

    QJsonObject body;
    body["model"] = m_model;
    body["messages"] = messages;
    body["stream"] = true;
    if (!tools.isEmpty())
        body["tools"] = tools;

    QNetworkRequest req(QUrl(m_baseUrl + "/api/chat"));
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    m_reply = m_nam->post(req, QJsonDocument(body).toJson(QJsonDocument::Compact));

    connect(m_reply, &QIODevice::readyRead, this, &OllamaProvider::onReadyRead);
    connect(m_reply, &QNetworkReply::finished, this, &OllamaProvider::onReplyFinished);
}

void OllamaProvider::onReadyRead()
{
    m_buffer += m_reply->readAll();
    processBuffer();
}

void OllamaProvider::processBuffer()
{
    int idx;
    while ((idx = m_buffer.indexOf('\n')) >= 0) {
        QByteArray line = m_buffer.left(idx).trimmed();
        m_buffer = m_buffer.mid(idx + 1);
        if (line.isEmpty())
            continue;

        auto doc = QJsonDocument::fromJson(line);
        if (doc.isNull())
            continue;

        QJsonObject obj = doc.object();
        if (obj.value("done").toBool())
            continue;

        QJsonObject msg = obj.value("message").toObject();
        QString delta = msg.value("content").toString();
        if (!delta.isEmpty())
            emit tokenReceived(delta);

        QJsonArray toolCalls = msg.value("tool_calls").toArray();
        if (!toolCalls.isEmpty())
            emit toolCallsReceived(toolCalls);
    }
}

void OllamaProvider::onReplyFinished()
{
    if (!m_reply)
        return;

    m_buffer += m_reply->readAll();
    processBuffer();

    QNetworkReply::NetworkError err = m_reply->error();
    QString errorMsg;
    if (err != QNetworkReply::NoError
        && err != QNetworkReply::OperationCanceledError) {
        errorMsg = m_reply->errorString();
    }
    m_reply->deleteLater();
    m_reply = nullptr;
    m_buffer.clear();

    if (errorMsg.isEmpty())
        emit finished();
    else
        emit error(errorMsg);
}

void OllamaProvider::abort()
{
    if (m_reply) {
        QNetworkReply *old = m_reply;
        m_reply = nullptr;
        disconnect(old, nullptr, this, nullptr);
        old->abort();
        old->deleteLater();
    }
    m_buffer.clear();
}

void OllamaProvider::checkConnection()
{
    QNetworkRequest req(QUrl(m_baseUrl + "/api/tags"));
    QNetworkReply *reply = m_nam->get(req);
    connect(reply, &QNetworkReply::finished, this, &OllamaProvider::onCheckReplyFinished);
}

void OllamaProvider::preloadModel()
{
    QJsonObject body;
    body["model"] = m_model;
    body["prompt"] = ".";
    body["stream"] = false;

    QNetworkRequest req(QUrl(m_baseUrl + "/api/generate"));
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    QNetworkReply *reply = m_nam->post(req, QJsonDocument(body).toJson(QJsonDocument::Compact));
    connect(reply, &QNetworkReply::finished, reply, &QObject::deleteLater);
}

void OllamaProvider::onCheckReplyFinished()
{
    auto *reply = qobject_cast<QNetworkReply *>(sender());
    if (!reply)
        return;
    bool ok = (reply->error() == QNetworkReply::NoError);
    reply->deleteLater();
    emit connectionChecked(ok);
}
