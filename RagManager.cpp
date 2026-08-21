#include "RagManager.h"
#include "VectorStore.h"
#include "EmbeddingService.h"
#include "Database.h"
#include "DocumentImporter.h"
#include "TextChunker.h"
#include <QtConcurrent>
#include <QFutureWatcher>
#include <QFileInfo>
#include <QSqlQuery>
#include <QSqlDatabase>

RagManager::RagManager(QObject *parent)
    : QObject(parent)
{
}

void RagManager::setEmbeddingService(EmbeddingService *emb)
{
    if (m_embedding)
        disconnect(m_embedding, nullptr, this, nullptr);
    m_embedding = emb;
    if (!m_embedding)
        return;

    connect(m_embedding, &EmbeddingService::embeddingsReady,
            this, &RagManager::onEmbeddingsReady);
    connect(m_embedding, &EmbeddingService::embeddingReady,
            this, &RagManager::onQueryEmbeddingReady);
}

bool RagManager::hasDocuments() const
{
    if (!m_store)
        return false;
    return m_store->totalChunks() > 0;
}

void RagManager::importDocument(const QString &filePath)
{
    if (!m_store || !m_embedding) {
        emit importError(QFileInfo(filePath).fileName(), "系统未就绪");
        return;
    }

    QString fileName = QFileInfo(filePath).fileName();

    auto *watcher = new QFutureWatcher<ExtractedDocument>(this);
    connect(watcher, &QFutureWatcher<ExtractedDocument>::finished, this, [this, watcher, fileName]() {
        ExtractedDocument doc = watcher->result();
        watcher->deleteLater();

        if (doc.text.isEmpty()) {
            emit importError(fileName, "文档内容为空");
            return;
        }

        auto chunks = TextChunker::chunk(doc.text);
        if (chunks.isEmpty()) {
            emit importError(fileName, "无法分块");
            return;
        }

        qint64 docId = m_store->addDocument(fileName, doc.format);
        if (docId < 0) {
            emit importError(fileName, "无法创建文档记录");
            return;
        }

        m_pending.fileName = fileName;
        m_pending.docId = docId;

        QStringList texts;
        for (const auto &c : chunks)
            texts.append(c.text);
        m_pending.chunks = texts;

        emit importProgress(fileName, 0, texts.size());

        m_embedding->embed(texts);
    });

    watcher->setFuture(QtConcurrent::run([filePath]() {
        return DocumentImporter::extract(filePath);
    }));
}

void RagManager::onEmbeddingsReady(const QVector<QVector<float>> &embeddings)
{
    if (embeddings.isEmpty() || m_pending.docId == 0)
        return;

    m_store->addChunks(m_pending.docId, m_pending.chunks, embeddings);

    emit importFinished(m_pending.docId, m_pending.fileName, embeddings.size());
    m_pending = {};
}

void RagManager::searchAndAugment(const QString &query, int topK)
{
    if (!m_store || !m_embedding || !m_ready) {
        emit searchReady({}, query);
        return;
    }

    m_pendingQuery = query;
    m_embedding->embedOne(query);
}

void RagManager::onQueryEmbeddingReady(const QVector<float> &embedding)
{
    if (m_pendingQuery.isEmpty())
        return;

    auto results = m_store->search(embedding, 5);

    QStringList contextChunks;
    for (const auto &r : results)
        contextChunks.append(r.text);

    QString augmented = m_pendingQuery;
    if (!contextChunks.isEmpty()) {
        QString context = contextChunks.join("\n\n---\n\n");
        augmented = QString("基于以下知识库内容回答用户问题。\n\n"
                            "【知识库参考】\n%1\n\n"
                            "【用户问题】\n%2").arg(context, m_pendingQuery);
    }

    emit searchReady(contextChunks, augmented);
    m_pendingQuery.clear();
}
