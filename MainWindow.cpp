#include "MainWindow.h"
#include "ChatEngine.h"
#include "OllamaProvider.h"
#include "Database.h"
#include "ChatWidget.h"
#include "VisionEngine.h"
#include "EmbeddingService.h"
#include "VectorStore.h"
#include "RagManager.h"
#include "AgentRouter.h"
#include "KnowledgeBaseWidget.h"
#include "ToolRegistry.h"
#include "Tools.h"

#include <QSplitter>
#include <QTabWidget>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QAction>
#include <QMenuBar>
#include <QStatusBar>
#include <QMessageBox>
#include <QInputDialog>
#include <QDialog>
#include <QDialogButtonBox>
#include <QLineEdit>
#include <QSpinBox>
#include <QTextEdit>
#include <QCheckBox>
#include <QStandardPaths>
#include <QDir>
#include <QDateTime>
#include <QCoreApplication>
#include <QComboBox>
#include <QCheckBox>
#include <QJsonObject>
#include "ITool.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    m_db = new Database(this);
    QString dataDir = QCoreApplication::applicationDirPath() + "/data";
    QDir().mkpath(dataDir);
    m_db->open(dataDir + "/data.db");

    QString ollamaUrl = m_db->setting("ollama_url", "http://localhost:11434");
    QString modelName = m_db->setting("model", "qwen2.5:1.5b");
    QString visionModel = m_db->setting("vision_model", "qwen3-vl:4b");
    QString embModel = m_db->setting("embedding_model", "bge-small-zh");
    QString systemPrompt = m_db->setting("system_prompt",
        "你是一个智能AI助手，能够帮助用户回答问题和完成任务。请用中文回复。");
    int contextWindow = m_db->setting("context_window", "2048").toInt();

    m_provider = new OllamaProvider(this);
    m_provider->setBaseUrl(ollamaUrl);
    m_provider->setModel(modelName);

    m_vision = new VisionEngine(this);
    m_vision->setBaseUrl(ollamaUrl);
    m_vision->setModel(visionModel);

    m_embedding = new EmbeddingService(this);
    m_embedding->setBaseUrl(ollamaUrl);
    m_embedding->setModel(embModel);

    m_vectorStore = new VectorStore(this);
    m_vectorStore->open(dataDir + "/data.db");

    m_rag = new RagManager(this);
    m_rag->setVectorStore(m_vectorStore);
    m_rag->setEmbeddingService(m_embedding);
    m_rag->setDatabase(m_db);
    m_rag->setReady(true);

    m_toolRegistry = &ToolRegistry::instance();
    registerAllTools(*m_toolRegistry, m_vectorStore, m_embedding);

    m_agent = new AgentRouter(this);
    m_agent->setProvider(m_provider);
    m_agent->setToolRegistry(m_toolRegistry);

    m_engine = new ChatEngine(this);
    m_engine->setProvider(m_provider);
    m_engine->setVisionEngine(m_vision);
    m_engine->setDatabase(m_db);
    m_engine->setRagManager(m_rag);
    m_engine->setAgentRouter(m_agent);
    m_engine->setSystemPrompt(systemPrompt);
    m_engine->setContextWindow(contextWindow);

    m_engine->setVisionModel(visionModel);
    m_engine->setRagEnabled(m_db->setting("rag_enabled", "0").toInt() != 0);
    m_engine->setAgentEnabled(m_db->setting("agent_enabled", "0").toInt() != 0);

    setupUi();
    connectAll();

    refreshConversationList();
    m_kbWidget->refresh();
    m_provider->checkConnection();
    m_provider->preloadModel();
    updateStatusBar();
}

void MainWindow::setupUi()
{
    setWindowTitle("AI 智能助手");
    resize(1000, 700);

    auto *splitter = new QSplitter(Qt::Horizontal);

    auto *sidebar = new QWidget;
    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(240);
    sidebar->setStyleSheet(
        "#sidebar { background: #f1f4f8; border-right: 1px solid #dde2e8; }");

    auto *sideLayout = new QVBoxLayout(sidebar);
    sideLayout->setContentsMargins(8, 8, 8, 8);
    sideLayout->setSpacing(8);

    auto *newChatBtn = new QPushButton("+ 新对话");
    newChatBtn->setObjectName("newChat");
    newChatBtn->setCursor(Qt::PointingHandCursor);
    newChatBtn->setStyleSheet(
        "#newChat { background: #2b5fd9; color: white; border: none; "
        "border-radius: 6px; padding: 10px; font-size: 14px; font-weight: bold; }"
        "#newChat:hover { background: #1e4fb8; }");
    sideLayout->addWidget(newChatBtn);

    m_sideTabs = new QTabWidget;
    m_sideTabs->setStyleSheet(
        "QTabWidget::pane { border: none; background: transparent; }"
        "QTabBar::tab { background: #e0e6f0; padding: 6px 12px; "
        "border-radius: 4px; margin-right: 2px; font-size: 13px; }"
        "QTabBar::tab:selected { background: #2b5fd9; color: white; }");

    m_convList = new QListWidget;
    m_convList->setStyleSheet(
        "QListWidget { background: transparent; border: none; outline: none; }"
        "QListWidget::item { padding: 8px 12px; border-radius: 4px; }"
        "QListWidget::item:selected { background: #e8eefb; color: #2b5fd9; }"
        "QListWidget::item:hover { background: #e0e6f0; }");
    m_sideTabs->addTab(m_convList, "对话");

    m_kbWidget = new KnowledgeBaseWidget;
    m_sideTabs->addTab(m_kbWidget, "知识库");

    sideLayout->addWidget(m_sideTabs, 1);

    splitter->addWidget(sidebar);

    // 右侧主区域：顶部工具栏 + 对话区 + Agent 日志面板
    auto *rightPanel = new QWidget;
    auto *rightLayout = new QVBoxLayout(rightPanel);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(0);

    // 顶部工具栏
    auto *toolbar = new QWidget;
    toolbar->setFixedHeight(44);
    toolbar->setStyleSheet(
        "QWidget { background: white; border-bottom: 1px solid #dde2e8; }");
    auto *toolbarLayout = new QHBoxLayout(toolbar);
    toolbarLayout->setContentsMargins(12, 6, 12, 6);
    toolbarLayout->setSpacing(10);

    auto *modelLabel = new QLabel("模型:");
    modelLabel->setStyleSheet("color: #5a6577; font-size: 13px;");

    m_modelCombo = new QComboBox;
    m_modelCombo->setEditable(true);
    m_modelCombo->setMinimumWidth(180);
    m_modelCombo->addItem("qwen2.5:1.5b");
    m_modelCombo->addItem("qwen2.5:7b");
    m_modelCombo->addItem("qwen2.5:14b");
    m_modelCombo->addItem("qwen3:8b");
    m_modelCombo->addItem("deepseek-r1:7b");
    m_modelCombo->addItem("llama3.1:8b");
    m_modelCombo->setCurrentText(m_provider->model());
    m_modelCombo->setStyleSheet(
        "QComboBox { padding: 4px 8px; border: 1px solid #dde2e8; "
        "border-radius: 4px; background: #fafbfc; font-size: 13px; }"
        "QComboBox:hover { border-color: #2b5fd9; }"
        "QComboBox:focus { border-color: #2b5fd9; }"
        "QComboBox QAbstractItemView { border: 1px solid #dde2e8; "
        "border-radius: 4px; padding: 4px; }");

    m_ragCheck = new QCheckBox("知识库 RAG");
    m_ragCheck->setChecked(m_engine->ragEnabled());
    m_ragCheck->setStyleSheet(
        "QCheckBox { font-size: 13px; color: #2b2b2b; spacing: 4px; }"
        "QCheckBox::indicator { width: 14px; height: 14px; border-radius: 3px; "
        "border: 1px solid #c0c5cc; }"
        "QCheckBox::indicator:checked { background: #2b5fd9; border-color: #2b5fd9; }");

    m_agentCheck = new QCheckBox("AI Agent");
    m_agentCheck->setChecked(m_engine->agentEnabled());
    m_agentCheck->setStyleSheet(
        "QCheckBox { font-size: 13px; color: #2b2b2b; spacing: 4px; }"
        "QCheckBox::indicator { width: 14px; height: 14px; border-radius: 3px; "
        "border: 1px solid #c0c5cc; }"
        "QCheckBox::indicator:checked { background: #2b5fd9; border-color: #2b5fd9; }");

    toolbarLayout->addWidget(modelLabel);
    toolbarLayout->addWidget(m_modelCombo);
    toolbarLayout->addSpacing(8);
    toolbarLayout->addWidget(m_ragCheck);
    toolbarLayout->addWidget(m_agentCheck);
    toolbarLayout->addStretch();

    rightLayout->addWidget(toolbar);

    // 对话区 + Agent 日志（可折叠）
    auto *chatSplitter = new QSplitter(Qt::Vertical);
    m_chatWidget = new ChatWidget;
    chatSplitter->addWidget(m_chatWidget);

    // Agent 工具调用日志面板
    auto *agentPanel = new QWidget;
    auto *agentLayout = new QVBoxLayout(agentPanel);
    agentLayout->setContentsMargins(0, 0, 0, 0);
    agentLayout->setSpacing(0);

    auto *agentHeader = new QWidget;
    agentHeader->setFixedHeight(32);
    agentHeader->setStyleSheet(
        "QWidget { background: #f1f4f8; border-top: 1px solid #dde2e8; "
        "border-bottom: 1px solid #dde2e8; }");
    auto *agentHeaderLayout = new QHBoxLayout(agentHeader);
    agentHeaderLayout->setContentsMargins(12, 4, 12, 4);
    auto *agentTitle = new QLabel("🛠  工具调用过程");
    agentTitle->setStyleSheet("font-size: 13px; font-weight: bold; color: #2b2b2b;");
    auto *agentClearBtn = new QPushButton("清空");
    agentClearBtn->setFixedHeight(22);
    agentClearBtn->setStyleSheet(
        "QPushButton { background: transparent; border: 1px solid #c0c5cc; "
        "border-radius: 3px; padding: 0 8px; font-size: 12px; color: #5a6577; }"
        "QPushButton:hover { background: #e0e6f0; }");
    agentHeaderLayout->addWidget(agentTitle);
    agentHeaderLayout->addStretch();
    agentHeaderLayout->addWidget(agentClearBtn);

    m_agentLog = new QListWidget;
    m_agentLog->setStyleSheet(
        "QListWidget { border: none; background: #fafbfc; font-size: 12px; }"
        "QListWidget::item { padding: 6px 12px; border-bottom: 1px solid #eceef0; }");
    m_agentLog->setVisible(false); // 默认隐藏，Agent 模式启用时显示

    agentLayout->addWidget(agentHeader);
    agentLayout->addWidget(m_agentLog);

    chatSplitter->addWidget(agentPanel);
    chatSplitter->setStretchFactor(0, 1);
    chatSplitter->setStretchFactor(1, 0);
    chatSplitter->setHandleWidth(1);

    rightLayout->addWidget(chatSplitter, 1);

    splitter->addWidget(rightPanel);
    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 1);
    splitter->setHandleWidth(1);

    setCentralWidget(splitter);

    setupMenuBar();

    m_statusLabel = new QLabel;
    m_modelLabel = new QLabel;
    statusBar()->addWidget(m_statusLabel);
    statusBar()->addPermanentWidget(m_modelLabel);

    connect(newChatBtn, &QPushButton::clicked, this, &MainWindow::onNewChat);
    connect(m_modelCombo, &QComboBox::textActivated,
            this, &MainWindow::onModelChanged);
    connect(m_ragCheck, &QCheckBox::toggled,
            this, &MainWindow::onRagToggled);
    connect(m_agentCheck, &QCheckBox::toggled,
            this, &MainWindow::onAgentToggled);
    connect(agentClearBtn, &QPushButton::clicked,
            m_agentLog, &QListWidget::clear);
}

void MainWindow::setupMenuBar()
{
    auto *fileMenu = menuBar()->addMenu("文件");
    fileMenu->addAction("新建对话", QKeySequence::New,
                         this, &MainWindow::onNewChat);
    fileMenu->addSeparator();
    fileMenu->addAction("退出", QKeySequence::Quit,
                         this, &QMainWindow::close);

    auto *setMenu = menuBar()->addMenu("设置");
    setMenu->addAction("首选项…", this, &MainWindow::onSettings);

    auto *helpMenu = menuBar()->addMenu("帮助");
    helpMenu->addAction("关于", this, &MainWindow::onAbout);
}

void MainWindow::connectAll()
{
    connect(m_engine, &ChatEngine::messageAdded,
            m_chatWidget, &ChatWidget::addMessage);
    connect(m_engine, &ChatEngine::tokenReceived,
            m_chatWidget, &ChatWidget::appendTokenToMessage);
    connect(m_engine, &ChatEngine::messageFinished,
            m_chatWidget, &ChatWidget::finishMessage);
    connect(m_engine, &ChatEngine::streamingChanged,
            m_chatWidget, &ChatWidget::setStreaming);
    connect(m_engine, &ChatEngine::conversationChanged,
            this, &MainWindow::onConversationChanged);
    connect(m_engine, &ChatEngine::error,
            this, &MainWindow::onError);

    connect(m_chatWidget, &ChatWidget::messageSent,
            m_engine, &ChatEngine::sendMessage);
    connect(m_chatWidget, &ChatWidget::abortRequested,
            m_engine, &ChatEngine::abort);

    connect(m_convList, &QListWidget::currentRowChanged,
            this, &MainWindow::onConversationSelected);
    m_convList->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_convList, &QListWidget::customContextMenuRequested,
            this, &MainWindow::onConversationContextMenu);

    connect(m_provider, &OllamaProvider::connectionChecked,
            this, &MainWindow::onConnectionChecked);

    m_kbWidget->setVectorStore(m_vectorStore);
    m_kbWidget->setRagManager(m_rag);
    connect(m_rag, &RagManager::importProgress,
            m_kbWidget, &KnowledgeBaseWidget::onImportProgress);
    connect(m_rag, &RagManager::importFinished,
            m_kbWidget, &KnowledgeBaseWidget::onImportFinished);
    connect(m_rag, &RagManager::importError,
            m_kbWidget, &KnowledgeBaseWidget::onImportError);
    connect(m_kbWidget, &KnowledgeBaseWidget::statusMessage,
            this, &MainWindow::onKbStatusMessage);

    connect(m_embedding, &EmbeddingService::error,
            this, [this](const QString &msg) { statusBar()->showMessage(msg, 5000); });

    connect(m_agent, &AgentRouter::toolCallStarted,
            this, &MainWindow::onAgentToolCall);
    connect(m_agent, &AgentRouter::toolCallFinished,
            this, &MainWindow::onAgentToolResult);
}

void MainWindow::onNewChat()
{
    m_chatWidget->clearMessages();
    m_engine->startNewConversation();
}

void MainWindow::onConversationSelected(int row)
{
    if (row < 0)
        return;
    auto *item = m_convList->item(row);
    if (!item)
        return;
    qint64 id = item->data(Qt::UserRole).toLongLong();
    m_chatWidget->clearMessages();
    m_engine->loadConversation(id);
}

void MainWindow::onConversationChanged(qint64 id, const QString &title)
{
    setWindowTitle(title.isEmpty() ? "AI 智能助手" : title + " — AI 智能助手");

    if (id == 0) {
        m_convList->blockSignals(true);
        m_convList->clearSelection();
        m_convList->blockSignals(false);
        return;
    }

    refreshConversationList();
}

void MainWindow::onConnectionChecked(bool connected)
{
    m_connected = connected;
    updateStatusBar();
}

void MainWindow::onError(const QString &msg)
{
    statusBar()->showMessage("错误: " + msg, 5000);
    QMessageBox::warning(this, "错误", msg);
}

void MainWindow::onKbStatusMessage(const QString &msg)
{
    statusBar()->showMessage(msg, 3000);
}

void MainWindow::onSettings()
{
    QDialog dlg(this);
    dlg.setWindowTitle("设置");
    dlg.setMinimumWidth(480);

    auto *layout = new QVBoxLayout(&dlg);
    layout->setSpacing(8);

    layout->addWidget(new QLabel("Ollama 服务地址:"));
    auto *urlEdit = new QLineEdit(m_provider->baseUrl());
    layout->addWidget(urlEdit);

    layout->addWidget(new QLabel("LLM 模型:"));
    auto *modelEdit = new QLineEdit(m_provider->model());
    layout->addWidget(modelEdit);

    layout->addWidget(new QLabel("视觉模型 (VLM):"));
    auto *visionEdit = new QLineEdit(m_vision->model());
    layout->addWidget(visionEdit);

    layout->addWidget(new QLabel("Embedding 模型:"));
    auto *embEdit = new QLineEdit(m_embedding->model());
    layout->addWidget(embEdit);

    layout->addWidget(new QLabel("系统提示词:"));
    auto *promptEdit = new QTextEdit;
    promptEdit->setPlainText(m_db->setting("system_prompt",
        "你是一个智能AI助手，能够帮助用户回答问题和完成任务。请用中文回复。"));
    promptEdit->setFixedHeight(80);
    layout->addWidget(promptEdit);

    layout->addWidget(new QLabel("上下文窗口 (tokens):"));
    auto *ctxSpin = new QSpinBox;
    ctxSpin->setRange(512, 32768);
    ctxSpin->setValue(m_db->setting("context_window", "2048").toInt());
    layout->addWidget(ctxSpin);

    auto *ragCheck = new QCheckBox("启用 RAG 知识库增强（对话时自动检索文档）");
    ragCheck->setChecked(m_engine->ragEnabled());
    layout->addWidget(ragCheck);

    auto *agentCheck = new QCheckBox("启用 AI Agent 工具调用（自动选择工具执行任务）");
    agentCheck->setChecked(m_engine->agentEnabled());
    layout->addWidget(agentCheck);

    auto *btnBox = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    layout->addWidget(btnBox);

    connect(btnBox, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(btnBox, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

    if (dlg.exec() != QDialog::Accepted)
        return;

    m_provider->setBaseUrl(urlEdit->text());
    m_provider->setModel(modelEdit->text());
    m_vision->setBaseUrl(urlEdit->text());
    m_vision->setModel(visionEdit->text());
    m_embedding->setBaseUrl(urlEdit->text());
    m_embedding->setModel(embEdit->text());
    m_engine->setSystemPrompt(promptEdit->toPlainText());
    m_engine->setContextWindow(ctxSpin->value());
    m_engine->setVisionModel(visionEdit->text());
    m_engine->setRagEnabled(ragCheck->isChecked());
    m_engine->setAgentEnabled(agentCheck->isChecked());

    m_db->setSetting("ollama_url", urlEdit->text());
    m_db->setSetting("model", modelEdit->text());
    m_db->setSetting("vision_model", visionEdit->text());
    m_db->setSetting("embedding_model", embEdit->text());
    m_db->setSetting("system_prompt", promptEdit->toPlainText());
    m_db->setSetting("context_window", QString::number(ctxSpin->value()));
    m_db->setSetting("rag_enabled", ragCheck->isChecked() ? "1" : "0");
    m_db->setSetting("agent_enabled", agentCheck->isChecked() ? "1" : "0");

    // 同步顶部工具栏
    if (m_modelCombo->currentText() != modelEdit->text())
        m_modelCombo->setCurrentText(modelEdit->text());
    if (m_ragCheck->isChecked() != ragCheck->isChecked())
        m_ragCheck->setChecked(ragCheck->isChecked());
    if (m_agentCheck->isChecked() != agentCheck->isChecked())
        m_agentCheck->setChecked(agentCheck->isChecked());

    updateStatusBar();
    m_provider->checkConnection();
}

void MainWindow::onAbout()
{
    QMessageBox::about(this, "关于",
        "<h3>AI 智能助手</h3>"
        "<p>基于 Qt 6 + Ollama 的多模态 AI 智能助手</p>"
        "<p>支持文本对话、图像理解、RAG 知识库、AI Agent 工具调用</p>"
        "<p style='color:#888;'>P1-P4 全模块版本</p>");
}

void MainWindow::onConversationContextMenu(const QPoint &pos)
{
    auto *item = m_convList->itemAt(pos);
    if (!item)
        return;

    qint64 id = item->data(Qt::UserRole).toLongLong();

    QMenu menu(this);
    auto *renameAction = menu.addAction("重命名");
    auto *deleteAction = menu.addAction("删除对话");

    auto *selected = menu.exec(m_convList->mapToGlobal(pos));
    if (selected == renameAction) {
        bool ok;
        QString newTitle = QInputDialog::getText(this, "重命名对话",
            "新标题:", QLineEdit::Normal, item->text(), &ok);
        if (ok && !newTitle.isEmpty()) {
            m_db->renameConversation(id, newTitle);
            item->setText(newTitle);
            if (m_engine->currentConversationId() == id)
                setWindowTitle(newTitle + " — AI 智能助手");
        }
    } else if (selected == deleteAction) {
        auto btn = QMessageBox::question(this, "确认删除",
            "确定删除这个对话吗？此操作不可撤销。",
            QMessageBox::Yes | QMessageBox::No);
        if (btn == QMessageBox::Yes) {
            m_db->deleteConversation(id);
            if (m_engine->currentConversationId() == id)
                onNewChat();
            refreshConversationList();
        }
    }
}

void MainWindow::refreshConversationList()
{
    qint64 currentId = m_engine->currentConversationId();
    m_convList->blockSignals(true);
    m_convList->clear();

    auto convs = m_db->conversations();
    for (const auto &conv : convs) {
        auto *item = new QListWidgetItem(conv.second);
        item->setData(Qt::UserRole, conv.first);
        m_convList->addItem(item);
        if (conv.first == currentId)
            m_convList->setCurrentItem(item);
    }

    m_convList->blockSignals(false);
}

void MainWindow::updateStatusBar()
{
    if (m_connected) {
        m_statusLabel->setText("Ollama: 已连接");
        m_statusLabel->setStyleSheet("color: #16a34a; padding: 2px 8px;");
    } else {
        m_statusLabel->setText("Ollama: 未连接");
        m_statusLabel->setStyleSheet("color: #dc2626; padding: 2px 8px;");
    }
    m_modelLabel->setText("模型: " + m_provider->model());
    m_modelLabel->setStyleSheet("color: #5a6577; padding: 2px 8px;");
}

void MainWindow::onModelChanged(const QString &model)
{
    if (model.isEmpty() || model == m_provider->model())
        return;
    m_provider->setModel(model);
    m_db->setSetting("model", model);
    updateStatusBar();
    statusBar()->showMessage("已切换模型: " + model, 3000);
}

void MainWindow::onRagToggled(bool checked)
{
    m_engine->setRagEnabled(checked);
    m_db->setSetting("rag_enabled", checked ? "1" : "0");
    statusBar()->showMessage(checked ? "已启用知识库 RAG" : "已关闭知识库 RAG", 3000);
}

void MainWindow::onAgentToggled(bool checked)
{
    m_engine->setAgentEnabled(checked);
    m_db->setSetting("agent_enabled", checked ? "1" : "0");
    m_agentLog->setVisible(checked);
    if (checked) {
        m_agentLog->clear();
        auto *item = new QListWidgetItem("ℹ  Agent 模式已启用，AI 将根据需要自动调用工具", m_agentLog);
        item->setForeground(QColor("#5a6577"));
    }
    statusBar()->showMessage(checked ? "已启用 AI Agent 工具调用" : "已关闭 AI Agent", 3000);
}

void MainWindow::onAgentToolCall(const QString &toolName, const QJsonObject &params)
{
    QString paramStr;
    for (auto it = params.begin(); it != params.end(); ++it) {
        if (!paramStr.isEmpty())
            paramStr += ", ";
        paramStr += QString("%1=%2").arg(it.key(), it.value().toVariant().toString());
    }
    QString text = QString("▶ 调用工具: %1(%2)").arg(toolName, paramStr);
    auto *item = new QListWidgetItem(text, m_agentLog);
    item->setForeground(QColor("#2b5fd9"));
    m_agentLog->scrollToBottom();
}

void MainWindow::onAgentToolResult(const QString &toolName, const ToolResult &result)
{
    QString text;
    if (result.success) {
        QString output = result.output;
        if (output.size() > 200)
            output = output.left(200) + "...";
        text = QString("  ↳ %1 完成: %2").arg(toolName, output.simplified());
        auto *item = new QListWidgetItem(text, m_agentLog);
        item->setForeground(QColor("#16a34a"));
    } else {
        text = QString("  ↳ %1 失败: %2").arg(toolName, result.error);
        auto *item = new QListWidgetItem(text, m_agentLog);
        item->setForeground(QColor("#dc2626"));
    }
    m_agentLog->scrollToBottom();
}
