#pragma once

#include <QObject>
#include <QSqlDatabase>
#include <QVector>

struct VectorChunk
{
    qint64 id = 0;
    qint64 docId = 0;
    QString text;
    int index = 0;
    float score = 0.0f;
};

class VectorStore : public QObject
{
    Q_OBJECT
public:
    explicit VectorStore(QObject *parent = nullptr);

    bool open(const QString &path);
    bool openFromDatabase(const QSqlDatabase &db);

    qint64 addDocument(const QString &fileName, const QString &format, qint64 kbId = 1);
    void addChunk(qint64 docId, const QString &text, const QVector<float> &embedding, int index);
    void addChunks(qint64 docId, const QStringList &texts, const QVector<QVector<float>> &embeddings);

    QList<VectorChunk> search(const QVector<float> &query, int topK = 5, qint64 kbId = 1);
    QList<VectorChunk> getChunksByDocument(qint64 docId, int limit = -1);

    QList<QPair<qint64, QString>> documents(qint64 kbId = 1) const;
    void deleteDocument(qint64 docId);
    int chunkCount(qint64 docId) const;
    int totalChunks(qint64 kbId = 1) const;

    bool isReady() const { return m_ready; }

    static float cosineSimilarity(const QVector<float> &a, const QVector<float> &b);
    static QByteArray vectorToBlob(const QVector<float> &vec);
    static QVector<float> blobToVector(const QByteArray &blob);

private:
    QSqlDatabase m_db;
    bool m_ready = false;

    void createTables();
};
