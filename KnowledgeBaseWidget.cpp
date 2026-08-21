#include "KnowledgeBaseWidget.h"
#include "VectorStore.h"
#include "RagManager.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QListWidget>
#include <QProgressBar>
#include <QTextEdit>
#include <QFileDialog>
#include <QMessageBox>
#include <QFileInfo>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QMimeData>
#include <QUrl>
#include <QDateTime>

KnowledgeBaseWidget::KnowledgeBaseWidget(QWidget *parent)
    : QWidget(parent)
{
    setAcceptDrops(true);
    setupUi();
}

void KnowledgeBaseWidget::setupUi()
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(12, 12, 12, 12);
    layout->setSpacing(8);

    // 标题 + 统计
    auto *headerRow = new QHBoxLayout;
    auto *title = new QLabel("📚 知识库管理");
    title->setStyleSheet("font-size: 16px; font-weight: bold; color: #2b2b2b;");
    m_statsLabel = new QLabel("0 篇文档，0 个分块");
    m_statsLabel->setStyleSheet("color: #5a6577; font-size: 12px;");
    headerRow->addWidget(title);
    headerRow->addStretch();
    headerRow->addWidget(m_statsLabel);
    layout->addLayout(headerRow);

    // 按钮行
    auto *btnRow = new QHBoxLayout;
    m_importBtn = new QPushButton("＋ 导入文档");
    m_importBtn->setStyleSheet(
        "QPushButton { background: #2b5fd9; color: white; border: none; "
        "border-radius: 6px; padding: 8px 14px; font-size: 13px; font-weight: bold; }"
        "QPushButton:hover { background: #1e4fb8; }");
    m_importBtn->setCursor(Qt::PointingHandCursor);

    m_deleteBtn = new QPushButton("删除");
    m_deleteBtn->setStyleSheet(
        "QPushButton { background: #fff; color: #dc2626; border: 1px solid #fecaca; "
        "border-radius: 6px; padding: 8px 14px; font-size: 13px; }"
        "QPushButton:hover { background: #fef2f2; }");
    m_deleteBtn->setCursor(Qt::PointingHandCursor);

    m_refreshBtn = new QPushButton("刷新");
    m_refreshBtn->setStyleSheet(
        "QPushButton { background: #fff; color: #2b2b2b; border: 1px solid #dde2e8; "
        "border-radius: 6px; padding: 8px 14px; font-size: 13px; }"
        "QPushButton:hover { background: #f1f4f8; }");
    m_refreshBtn->setCursor(Qt::PointingHandCursor);

    btnRow->addWidget(m_importBtn);
    btnRow->addWidget(m_deleteBtn);
    btnRow->addWidget(m_refreshBtn);
    btnRow->addStretch();
    layout->addLayout(btnRow);

    // 进度条
    m_progress = new QProgressBar;
    m_progress->setRange(0, 100);
    m_progress->setValue(0);
    m_progress->setVisible(false);
    m_progress->setTextVisible(true);
    m_progress->setFormat("%p% - %v/%m 块");
    m_progress->setStyleSheet(
        "QProgressBar { border: 1px solid #dde2e8; border-radius: 4px; "
        "text-align: center; height: 22px; font-size: 12px; color: #2b2b2b; "
        "background: #fafbfc; }"
        "QProgressBar::chunk { background: linear-gradient(90deg, #2b5fd9, #4f83f5); "
        "border-radius: 3px; }");
    layout->addWidget(m_progress);

    // 文档列表
    m_docList = new QListWidget;
    m_docList->setStyleSheet(
        "QListWidget { border: 1px solid #dde2e8; border-radius: 6px; "
        "background: white; font-size: 13px; }"
        "QListWidget::item { padding: 10px 12px; border-bottom: 1px solid #f0f2f5; }"
        "QListWidget::item:selected { background: #e8eefb; color: #2b5fd9; }"
        "QListWidget::item:hover { background: #f7f9fc; }");
    layout->addWidget(m_docList, 1);

    // 文档详情
    auto *detailTitle = new QLabel("📋 文档详情");
    detailTitle->setStyleSheet("font-size: 13px; font-weight: bold; color: #2b2b2b;");
    layout->addWidget(detailTitle);

    m_detailView = new QTextEdit;
    m_detailView->setReadOnly(true);
    m_detailView->setFixedHeight(100);
    m_detailView->setStyleSheet(
        "QTextEdit { border: 1px solid #dde2e8; border-radius: 6px; "
        "background: #fafbfc; font-size: 12px; color: #5a6577; padding: 6px; }");
    m_detailView->setPlaceholderText("选择左侧文档查看详情");
    layout->addWidget(m_detailView);

    // 底部状态
    m_statusLabel = new QLabel("拖拽文档到此处或点击「导入文档」开始");
    m_statusLabel->setStyleSheet("color: #9aa1ac; font-size: 12px;");
    m_statusLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(m_statusLabel);

    connect(m_importBtn, &QPushButton::clicked, this, &KnowledgeBaseWidget::onImportClicked);
    connect(m_deleteBtn, &QPushButton::clicked, this, &KnowledgeBaseWidget::onDeleteClicked);
    connect(m_refreshBtn, &QPushButton::clicked, this, &KnowledgeBaseWidget::onRefreshClicked);
    connect(m_docList, &QListWidget::currentItemChanged,
            this, &KnowledgeBaseWidget::onDocSelected);
}

void KnowledgeBaseWidget::dragEnterEvent(QDragEnterEvent *event)
{
    if (event->mimeData()->hasUrls())
        event->acceptProposedAction();
}

void KnowledgeBaseWidget::dropEvent(QDropEvent *event)
{
    QStringList paths;
    for (const auto &url : event->mimeData()->urls()) {
        QString path = url.toLocalFile();
        QFileInfo info(path);
        if (info.isFile()) {
            QString ext = info.suffix().toLower();
            if (ext == "txt" || ext == "md" || ext == "markdown" || ext == "docx")
                paths.append(path);
        }
    }
    if (!paths.isEmpty())
        importFiles(paths);
    event->acceptProposedAction();
}

void KnowledgeBaseWidget::refresh()
{
    if (!m_store) {
        m_statusLabel->setText("向量存储未初始化");
        return;
    }
    m_docList->clear();
    auto docs = m_store->documents();
    int totalChunks = m_store->totalChunks();

    for (const auto &doc : docs) {
        int chunks = m_store->chunkCount(doc.first);
        QString text = QString("📄 %1\n     %2 个文本块").arg(doc.second).arg(chunks);
        auto *item = new QListWidgetItem(text, m_docList);
        item->setData(Qt::UserRole, doc.first);
        item->setSizeHint(QSize(0, 48));
    }

    m_statsLabel->setText(QString("%1 篇文档，%2 个分块").arg(docs.size()).arg(totalChunks));
    m_statusLabel->setText(docs.isEmpty() ? "知识库为空，导入文档后即可使用 RAG 增强问答"
                                           : "就绪");
}

void KnowledgeBaseWidget::onDocSelected()
{
    auto *item = m_docList->currentItem();
    if (!item || !m_store) {
        m_detailView->clear();
        return;
    }
    qint64 docId = item->data(Qt::UserRole).toLongLong();

    QString docName;
    auto docs = m_store->documents();
    for (const auto &d : docs) {
        if (d.first == docId) {
            docName = d.second;
            break;
        }
    }

    int chunks = m_store->chunkCount(docId);
    auto chunkList = m_store->getChunksByDocument(docId, 3);

    QString detail = QString("📄 文件名: %1\n").arg(docName);
    detail += QString("🧩 分块数量: %1\n").arg(chunks);
    detail += QString("📊 存储位置: SQLite 向量库\n\n");

    if (!chunkList.isEmpty()) {
        detail += "--- 前 3 个分块预览 ---\n\n";
        for (int i = 0; i < qMin(3, chunkList.size()); ++i) {
            QString text = chunkList[i].text;
            if (text.size() > 150)
                text = text.left(150) + "...";
            detail += QString("[块 %1] %2\n\n").arg(i + 1).arg(text);
        }
    }
    m_detailView->setPlainText(detail);
}

void KnowledgeBaseWidget::onImportClicked()
{
    auto paths = QFileDialog::getOpenFileNames(
        this, "选择文档导入", QString(),
        "支持的文档 (*.txt *.md *.markdown *.docx);;"
        "文本文件 (*.txt);;"
        "Markdown (*.md *.markdown);;"
        "Word 文档 (*.docx);;"
        "所有文件 (*)");
    if (paths.isEmpty())
        return;
    importFiles(paths);
}

void KnowledgeBaseWidget::importFiles(const QStringList &paths)
{
    if (!m_rag)
        return;

    m_progress->setVisible(true);
    m_progress->setRange(0, paths.size() * 100);
    m_progress->setValue(0);
    m_importBtn->setEnabled(false);
    m_statusLabel->setText(QString("正在导入 %1 个文件...").arg(paths.size()));

    for (const QString &path : paths) {
        m_rag->importDocument(path);
    }
}

void KnowledgeBaseWidget::onDeleteClicked()
{
    auto *item = m_docList->currentItem();
    if (!item) {
        QMessageBox::information(this, "提示", "请先选择要删除的文档");
        return;
    }
    qint64 docId = item->data(Qt::UserRole).toLongLong();
    QString fileName = item->text();

    auto ret = QMessageBox::question(this, "确认删除",
        QString("确定要删除「%1」吗？\n该文档的所有向量分块将被永久删除。")
            .arg(fileName.split('\n').first().mid(2)),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (ret != QMessageBox::Yes)
        return;

    m_store->deleteDocument(docId);
    refresh();
    emit statusMessage("已删除文档");
}

void KnowledgeBaseWidget::onRefreshClicked()
{
    refresh();
    emit statusMessage("已刷新");
}

void KnowledgeBaseWidget::onImportProgress(const QString &fileName, int current, int total)
{
    m_statusLabel->setText(QString("🔄 向量化中: %1 (%2/%3)").arg(fileName).arg(current).arg(total));
    if (total > 0) {
        m_progress->setMaximum(total);
        m_progress->setValue(current);
    }
}

void KnowledgeBaseWidget::onImportFinished(qint64 docId, const QString &fileName, int chunkCount)
{
    m_progress->setVisible(false);
    m_importBtn->setEnabled(true);
    m_statusLabel->setText(QString("✅ 导入完成: %1 (%2 块)").arg(fileName).arg(chunkCount));
    refresh();
    emit statusMessage("导入完成: " + fileName);
}

void KnowledgeBaseWidget::onImportError(const QString &fileName, const QString &error)
{
    m_progress->setVisible(false);
    m_importBtn->setEnabled(true);
    m_statusLabel->setText(QString("❌ 导入失败: %1").arg(fileName));
    QMessageBox::warning(this, "导入失败",
        QString("文件: %1\n错误: %2").arg(fileName, error));
}
