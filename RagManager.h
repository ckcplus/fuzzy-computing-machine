#pragma once

#include <QObject>
#include <QStringList>

class VectorStore;
class EmbeddingService;
class Database;

class RagManager : public QObject
{
    Q_OBJECT
public:
    explicit RagManager(QObject *parent = nullptr);

    void setVectorStore(VectorStore *store) { m_store = store; }
    void setEmbeddingService(EmbeddingService *emb);
    void setDatabase(Database *db) { m_db = db; }

    void importDocument(const QString &filePath);
    void searchAndAugment(const QString &query, int topK = 5);

    bool isReady() const { return m_ready; }
    void setReady(bool ready) { m_ready = ready; }
    bool hasDocuments() const;

signals:
    void importProgress(const QString &fileName, int current, int total);
    void importFinished(qint64 docId, const QString &fileName, int chunkCount);
    void importError(const QString &fileName, const QString &error);
    void searchReady(const QStringList &contextChunks, const QString &augmentedPrompt);

private slots:
    void onEmbeddingsReady(const QVector<QVector<float>> &embeddings);
    void onQueryEmbeddingReady(const QVector<float> &embedding);

private:
    VectorStore *m_store = nullptr;
    EmbeddingService *m_embedding = nullptr;
    Database *m_db = nullptr;
    bool m_ready = false;

    struct PendingDoc {
        QString fileName;
        QStringList chunks;
        qint64 docId = 0;
    };
    PendingDoc m_pending;

    QString m_pendingQuery;
};
