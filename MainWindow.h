#pragma once

#include <QMainWindow>

class ChatEngine;
class OllamaProvider;
class Database;
class ChatWidget;
class QListWidget;
class QLabel;
class QComboBox;
class QCheckBox;
class VisionEngine;
class EmbeddingService;
class VectorStore;
class RagManager;
class AgentRouter;
class KnowledgeBaseWidget;
class ToolRegistry;
class QTabWidget;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void onNewChat();
    void onConversationSelected(int row);
    void onConversationChanged(qint64 id, const QString &title);
    void onConnectionChecked(bool connected);
    void onError(const QString &msg);
    void onSettings();
    void onAbout();
    void onConversationContextMenu(const QPoint &pos);
    void onKbStatusMessage(const QString &msg);
    void onModelChanged(const QString &model);
    void onRagToggled(bool checked);
    void onAgentToggled(bool checked);
    void onAgentToolCall(const QString &toolName, const QJsonObject &params);
    void onAgentToolResult(const QString &toolName, const struct ToolResult &result);

private:
    Database *m_db = nullptr;
    OllamaProvider *m_provider = nullptr;
    ChatEngine *m_engine = nullptr;
    ChatWidget *m_chatWidget = nullptr;
    QListWidget *m_convList = nullptr;
    QLabel *m_statusLabel = nullptr;
    QLabel *m_modelLabel = nullptr;
    QComboBox *m_modelCombo = nullptr;
    QCheckBox *m_ragCheck = nullptr;
    QCheckBox *m_agentCheck = nullptr;
    QListWidget *m_agentLog = nullptr;
    bool m_connected = false;

    VisionEngine *m_vision = nullptr;
    EmbeddingService *m_embedding = nullptr;
    VectorStore *m_vectorStore = nullptr;
    RagManager *m_rag = nullptr;
    AgentRouter *m_agent = nullptr;
    KnowledgeBaseWidget *m_kbWidget = nullptr;
    ToolRegistry *m_toolRegistry = nullptr;
    QTabWidget *m_sideTabs = nullptr;

    void setupUi();
    void setupMenuBar();
    void connectAll();
    void refreshConversationList();
    void updateStatusBar();
};
