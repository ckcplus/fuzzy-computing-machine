#pragma once

#include "ILLMProvider.h"
#include <QNetworkAccessManager>

class QNetworkReply;

class OllamaProvider : public ILLMProvider
{
    Q_OBJECT
public:
    explicit OllamaProvider(QObject *parent = nullptr);

    void chat(const QJsonArray &messages, const QJsonObject &tools = {}) override;
    void setModel(const QString &model) override { m_model = model; }
    QString model() const override { return m_model; }
    void abort() override;

    void setBaseUrl(const QString &url) { m_baseUrl = url; }
    QString baseUrl() const override { return m_baseUrl; }

    void checkConnection();
    void preloadModel();

private slots:
    void onReadyRead();
    void onReplyFinished();
    void onCheckReplyFinished();

private:
    QNetworkAccessManager *m_nam;
    QNetworkReply *m_reply = nullptr;
    QString m_baseUrl = "http://localhost:11434";
    QString m_model = "qwen2.5:7b";
    QByteArray m_buffer;

    void processBuffer();
};
