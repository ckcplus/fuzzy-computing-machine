#include "VisionEngine.h"
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QImage>
#include <QBuffer>
#include <QFile>
#include <QUrl>
#include <QFileInfo>

VisionEngine::VisionEngine(QObject *parent)
    : QObject(parent)
    , m_nam(new QNetworkAccessManager(this))
{
}

QString VisionEngine::imageToBase64(const QString &path, int maxSize)
{
    QImage img(path);
    if (img.isNull())
        return {};

    if (img.width() > maxSize || img.height() > maxSize) {
        img = img.scaled(maxSize, maxSize, Qt::KeepAspectRatio,
                         Qt::SmoothTransformation);
    }

    QByteArray ba;
    QBuffer buf(&ba);
    buf.open(QIODevice::WriteOnly);

    QString suffix = QFileInfo(path).suffix().toLower();
    if (suffix == "jpg" || suffix == "jpeg")
        img.save(&buf, "JPEG", 85);
    else
        img.save(&buf, "PNG");

    return ba.toBase64();
}

void VisionEngine::analyzeImage(const QString &imagePath, const QString &question,
                                 const QJsonArray &contextMessages)
{
    if (m_reply) {
        QNetworkReply *old = m_reply;
        m_reply = nullptr;
        disconnect(old, nullptr, this, nullptr);
        old->abort();
        old->deleteLater();
    }
    m_buffer.clear();

    QString base64 = imageToBase64(imagePath);
    if (base64.isEmpty()) {
        emit error("无法加载图片: " + imagePath);
        return;
    }

    QJsonArray messages = contextMessages;

    QJsonObject userMsg;
    userMsg["role"] = "user";
    userMsg["content"] = question.isEmpty() ? "请描述这张图片的内容。" : question;
    userMsg["images"] = QJsonArray{base64};
    messages.append(userMsg);

    QJsonObject body;
    body["model"] = m_model;
    body["messages"] = messages;
    body["stream"] = true;

    QNetworkRequest req(QUrl(m_baseUrl + "/api/chat"));
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    m_reply = m_nam->post(req, QJsonDocument(body).toJson(QJsonDocument::Compact));

    connect(m_reply, &QIODevice::readyRead, this, &VisionEngine::onReadyRead);
    connect(m_reply, &QNetworkReply::finished, this, &VisionEngine::onReplyFinished);
}

void VisionEngine::onReadyRead()
{
    m_buffer += m_reply->readAll();
    processBuffer();
}

void VisionEngine::processBuffer()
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

        QString delta = obj.value("message").toObject().value("content").toString();
        if (!delta.isEmpty())
            emit tokenReceived(delta);
    }
}

void VisionEngine::onReplyFinished()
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

void VisionEngine::abort()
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
