#include "EmbeddingService.h"
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QUrl>

EmbeddingService::EmbeddingService(QObject *parent)
    : QObject(parent)
    , m_nam(new QNetworkAccessManager(this))
{
}

void EmbeddingService::embed(const QStringList &texts)
{
    requestEmbedding(texts);
}

void EmbeddingService::embedOne(const QString &text)
{
    requestEmbedding({text});
}

void EmbeddingService::requestEmbedding(const QStringList &texts)
{
    QJsonArray prompts;
    for (const auto &t : texts)
        prompts.append(t);

    QJsonObject body;
    body["model"] = m_model;
    body["input"] = prompts;

    QNetworkRequest req(QUrl(m_baseUrl + "/api/embed"));
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    QNetworkReply *reply = m_nam->post(req, QJsonDocument(body).toJson(QJsonDocument::Compact));
    reply->setProperty("batchSize", texts.size());
    connect(reply, &QNetworkReply::finished, this, &EmbeddingService::onReplyFinished);
}

void EmbeddingService::onReplyFinished()
{
    auto *reply = qobject_cast<QNetworkReply *>(sender());
    if (!reply)
        return;

    if (reply->error() != QNetworkReply::NoError) {
        emit error("Embedding 请求失败: " + reply->errorString());
        reply->deleteLater();
        return;
    }

    auto doc = QJsonDocument::fromJson(reply->readAll());
    reply->deleteLater();

    if (doc.isNull()) {
        emit error("Embedding 响应解析失败");
        return;
    }

    QJsonObject obj = doc.object();

    if (obj.contains("embeddings")) {
        QJsonArray embArray = obj.value("embeddings").toArray();
        QVector<QVector<float>> result;
        for (const auto &emb : embArray) {
            QJsonArray vec = emb.toArray();
            QVector<float> v;
            for (const auto &val : vec)
                v.append(static_cast<float>(val.toDouble()));
            result.append(v);
        }
        if (!result.isEmpty())
            m_vectorDim = result.first().size();
        emit embeddingsReady(result);
    } else if (obj.contains("embedding")) {
        QJsonArray vec = obj.value("embedding").toArray();
        QVector<float> v;
        for (const auto &val : vec)
            v.append(static_cast<float>(val.toDouble()));
        if (!v.isEmpty())
            m_vectorDim = v.size();
        emit embeddingReady(v);
    } else {
        emit error("Embedding 响应格式不正确");
    }
}
