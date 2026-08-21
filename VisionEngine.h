#pragma once

#include <QObject>
#include <QJsonArray>
#include <QJsonObject>

class QNetworkAccessManager;
class QNetworkReply;

class VisionEngine : public QObject
{
    Q_OBJECT
public:
    explicit VisionEngine(QObject *parent = nullptr);

    void setBaseUrl(const QString &url) { m_baseUrl = url; }
    QString baseUrl() const { return m_baseUrl; }

    void setModel(const QString &model) { m_model = model; }
    QString model() const { return m_model; }

    void analyzeImage(const QString &imagePath, const QString &question,
                      const QJsonArray &contextMessages = {});
    void abort();

    static QString imageToBase64(const QString &path, int maxSize = 1024);

signals:
    void tokenReceived(const QString &delta);
    void finished();
    void error(const QString &message);

private slots:
    void onReadyRead();
    void onReplyFinished();

private:
    QNetworkAccessManager *m_nam;
    QNetworkReply *m_reply = nullptr;
    QString m_baseUrl = "http://localhost:11434";
    QString m_model = "qwen3-vl:4b";
    QByteArray m_buffer;

    void processBuffer();
};
