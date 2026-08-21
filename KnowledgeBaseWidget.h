#pragma once

#include <QWidget>
#include <QListWidget>

class VectorStore;
class RagManager;
class QPushButton;
class QLabel;
class QProgressBar;
class QTextEdit;

class KnowledgeBaseWidget : public QWidget
{
    Q_OBJECT
public:
    explicit KnowledgeBaseWidget(QWidget *parent = nullptr);

    void setVectorStore(VectorStore *store) { m_store = store; }
    void setRagManager(RagManager *rag) { m_rag = rag; }

    void refresh();

signals:
    void statusMessage(const QString &msg);

public slots:
    void onImportClicked();
    void onDeleteClicked();
    void onRefreshClicked();
    void onImportProgress(const QString &fileName, int current, int total);
    void onImportFinished(qint64 docId, const QString &fileName, int chunkCount);
    void onImportError(const QString &fileName, const QString &error);
    void onDocSelected();

protected:
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private:
    VectorStore *m_store = nullptr;
    RagManager *m_rag = nullptr;

    QListWidget *m_docList;
    QPushButton *m_importBtn;
    QPushButton *m_deleteBtn;
    QPushButton *m_refreshBtn;
    QLabel *m_statusLabel;
    QLabel *m_statsLabel;
    QProgressBar *m_progress;
    QTextEdit *m_detailView;

    void setupUi();
    void importFiles(const QStringList &paths);
    QString formatSize(qint64 bytes) const;
};
