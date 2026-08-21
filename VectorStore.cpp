#include "VectorStore.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QDebug>
#include <cmath>
#include <cstring>
#include <algorithm>

VectorStore::VectorStore(QObject *parent)
    : QObject(parent)
{
}

bool VectorStore::open(const QString &path)
{
    if (m_db.isOpen())
        m_db.close();

    m_db = QSqlDatabase::addDatabase("QSQLITE", "vectorstore");
    m_db.setDatabaseName(path);

    if (!m_db.open()) {
        qWarning() << "VectorStore open failed:" << m_db.lastError().text();
        return false;
    }

    QSqlQuery pragma(m_db);
    pragma.exec("PRAGMA journal_mode=WAL");
    pragma.exec("PRAGMA busy_timeout=5000");

    createTables();
    m_ready = true;
    return true;
}

bool VectorStore::openFromDatabase(const QSqlDatabase &db)
{
    m_db = db;
    if (!m_db.isOpen()) {
        qWarning() << "VectorStore: database not open";
        return false;
    }
    createTables();
    m_ready = true;
    return true;
}

void VectorStore::createTables()
{
    QSqlQuery q(m_db);
    q.exec("CREATE TABLE IF NOT EXISTS kb_documents ("
           "id INTEGER PRIMARY KEY AUTOINCREMENT, "
           "kb_id INTEGER DEFAULT 1, "
           "filename TEXT NOT NULL, "
           "format TEXT, "
           "chunk_count INTEGER DEFAULT 0, "
           "created_at DATETIME DEFAULT CURRENT_TIMESTAMP)");

    q.exec("CREATE TABLE IF NOT EXISTS kb_chunks ("
           "id INTEGER PRIMARY KEY AUTOINCREMENT, "
           "doc_id INTEGER NOT NULL, "
           "kb_id INTEGER DEFAULT 1, "
           "seq INTEGER DEFAULT 0, "
           "text TEXT NOT NULL, "
           "embedding BLOB, "
           "FOREIGN KEY(doc_id) REFERENCES kb_documents(id) ON DELETE CASCADE)");

    q.exec("CREATE INDEX IF NOT EXISTS idx_chunks_doc ON kb_chunks(doc_id)");
    q.exec("CREATE INDEX IF NOT EXISTS idx_chunks_kb ON kb_chunks(kb_id)");
}

qint64 VectorStore::addDocument(const QString &fileName, const QString &format, qint64 kbId)
{
    QSqlQuery q(m_db);
    q.prepare("INSERT INTO kb_documents (kb_id, filename, format) VALUES (?, ?, ?)");
    q.addBindValue(kbId);
    q.addBindValue(fileName);
    q.addBindValue(format);
    if (!q.exec()) {
        qWarning() << "addDocument failed:" << q.lastError().text();
        return -1;
    }
    return q.lastInsertId().toLongLong();
}

void VectorStore::addChunk(qint64 docId, const QString &text, const QVector<float> &embedding, int index)
{
    QSqlQuery q(m_db);
    q.prepare("INSERT INTO kb_chunks (doc_id, kb_id, seq, text, embedding) "
              "VALUES (?, 1, ?, ?, ?)");
    q.addBindValue(docId);
    q.addBindValue(index);
    q.addBindValue(text);
    q.addBindValue(vectorToBlob(embedding));
    q.exec();

    QSqlQuery q2(m_db);
    q2.prepare("UPDATE kb_documents SET chunk_count = chunk_count + 1 WHERE id = ?");
    q2.addBindValue(docId);
    q2.exec();
}

void VectorStore::addChunks(qint64 docId, const QStringList &texts, const QVector<QVector<float>> &embeddings)
{
    if (texts.size() != embeddings.size())
        return;

    m_db.transaction();

    QSqlQuery q(m_db);
    q.prepare("INSERT INTO kb_chunks (doc_id, kb_id, seq, text, embedding) "
              "VALUES (?, 1, ?, ?, ?)");

    for (int i = 0; i < texts.size(); ++i) {
        q.addBindValue(docId);
        q.addBindValue(i);
        q.addBindValue(texts[i]);
        q.addBindValue(vectorToBlob(embeddings[i]));
        q.exec();
    }

    QSqlQuery q2(m_db);
    q2.prepare("UPDATE kb_documents SET chunk_count = ? WHERE id = ?");
    q2.addBindValue(texts.size());
    q2.addBindValue(docId);
    q2.exec();

    m_db.commit();
}

QList<VectorChunk> VectorStore::search(const QVector<float> &query, int topK, qint64 kbId)
{
    QList<VectorChunk> results;

    QSqlQuery q(m_db);
    q.prepare("SELECT id, doc_id, seq, text, embedding FROM kb_chunks WHERE kb_id = ?");
    q.addBindValue(kbId);
    if (!q.exec()) {
        qWarning() << "VectorStore search failed:" << q.lastError().text();
        return results;
    }

    QList<VectorChunk> all;
    while (q.next()) {
        VectorChunk c;
        c.id = q.value(0).toLongLong();
        c.docId = q.value(1).toLongLong();
        c.index = q.value(2).toInt();
        c.text = q.value(3).toString();
        QByteArray blob = q.value(4).toByteArray();
        QVector<float> emb = blobToVector(blob);
        c.score = cosineSimilarity(query, emb);
        all.append(c);
    }

    std::sort(all.begin(), all.end(), [](const VectorChunk &a, const VectorChunk &b) {
        return a.score > b.score;
    });

    int count = qMin(topK, all.size());
    for (int i = 0; i < count; ++i)
        results.append(all[i]);

    return results;
}

QList<QPair<qint64, QString>> VectorStore::documents(qint64 kbId) const
{
    QList<QPair<qint64, QString>> list;
    QSqlQuery q(m_db);
    q.prepare("SELECT id, filename FROM kb_documents WHERE kb_id = ? ORDER BY created_at DESC");
    q.addBindValue(kbId);
    if (q.exec()) {
        while (q.next())
            list.append({q.value(0).toLongLong(), q.value(1).toString()});
    }
    return list;
}

void VectorStore::deleteDocument(qint64 docId)
{
    QSqlQuery q(m_db);
    q.prepare("DELETE FROM kb_chunks WHERE doc_id = ?");
    q.addBindValue(docId);
    q.exec();

    q.prepare("DELETE FROM kb_documents WHERE id = ?");
    q.addBindValue(docId);
    q.exec();
}

int VectorStore::chunkCount(qint64 docId) const
{
    QSqlQuery q(m_db);
    q.prepare("SELECT COUNT(*) FROM kb_chunks WHERE doc_id = ?");
    q.addBindValue(docId);
    if (q.exec() && q.next())
        return q.value(0).toInt();
    return 0;
}

int VectorStore::totalChunks(qint64 kbId) const
{
    QSqlQuery q(m_db);
    q.prepare("SELECT COUNT(*) FROM kb_chunks WHERE kb_id = ?");
    q.addBindValue(kbId);
    if (q.exec() && q.next())
        return q.value(0).toInt();
    return 0;
}

QList<VectorChunk> VectorStore::getChunksByDocument(qint64 docId, int limit)
{
    QList<VectorChunk> result;
    QSqlQuery q(m_db);
    QString sql = "SELECT id, doc_id, chunk_text, chunk_index FROM kb_chunks "
                  "WHERE doc_id = ? ORDER BY chunk_index";
    if (limit > 0)
        sql += QString(" LIMIT %1").arg(limit);
    q.prepare(sql);
    q.addBindValue(docId);
    if (q.exec()) {
        while (q.next()) {
            VectorChunk chunk;
            chunk.id = q.value(0).toLongLong();
            chunk.docId = q.value(1).toLongLong();
            chunk.text = q.value(2).toString();
            chunk.index = q.value(3).toInt();
            result.append(chunk);
        }
    }
    return result;
}

float VectorStore::cosineSimilarity(const QVector<float> &a, const QVector<float> &b)
{
    if (a.size() != b.size() || a.isEmpty())
        return 0.0f;

    float dot = 0.0f;
    float normA = 0.0f;
    float normB = 0.0f;

    for (int i = 0; i < a.size(); ++i) {
        dot += a[i] * b[i];
        normA += a[i] * a[i];
        normB += b[i] * b[i];
    }

    float denom = std::sqrt(normA) * std::sqrt(normB);
    if (denom == 0.0f)
        return 0.0f;

    return dot / denom;
}

QByteArray VectorStore::vectorToBlob(const QVector<float> &vec)
{
    QByteArray blob;
    blob.resize(vec.size() * static_cast<int>(sizeof(float)));
    std::memcpy(blob.data(), vec.constData(), static_cast<size_t>(blob.size()));
    return blob;
}

QVector<float> VectorStore::blobToVector(const QByteArray &blob)
{
    int count = blob.size() / static_cast<int>(sizeof(float));
    QVector<float> vec(count);
    std::memcpy(vec.data(), blob.constData(), static_cast<size_t>(blob.size()));
    return vec;
}
