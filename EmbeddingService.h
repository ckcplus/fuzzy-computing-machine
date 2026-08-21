#pragma once

#include <QObject>
#include <QVector>

class QNetworkAccessManager;
class QNetworkReply;

class EmbeddingService : public QObject
{
    Q_OBJECT
public:
    explicit EmbeddingService(QObject *parent = nullptr);

    void setBaseUrl(const QString &url) { m_baseUrl = url; }
    QString baseUrl() const { return m_baseUrl; }
    void setModel(const QString &model) { m_model = model; }
    QString model() const { return m_model; }

    void embed(const QStringList &texts);
    void embedOne(const QString &text);

    int vectorDim() const { return m_vectorDim; }
    void setVectorDim(int dim) { m_vectorDim = dim; }

signals:
    void embeddingsReady(const QVector<QVector<float>> &embeddings);
    void embeddingReady(const QVector<float> &embedding);
    void error(const QString &message);

private slots:
    void onReplyFinished();

private:
    QNetworkAccessManager *m_nam;
    QString m_baseUrl = "http://localhost:11434";
    QString m_model = "bge-small-zh";
    int m_vectorDim = 512;

    void requestEmbedding(const QStringList &texts);
};
