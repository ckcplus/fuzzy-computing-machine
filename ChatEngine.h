#pragma once

#include <QObject>
#include "ChatMessage.h"

class ILLMProvider;
class VisionEngine;
class Database;
class RagManager;
class AgentRouter;

class ChatEngine : public QObject
{
    Q_OBJECT
public:
    explicit ChatEngine(QObject *parent = nullptr);

    void setProvider(ILLMProvider *provider);
    void setVisionEngine(VisionEngine *vision);
    void setDatabase(Database *db);
    void setRagManager(RagManager *rag);
    void setAgentRouter(AgentRouter *agent);

    void startNewConversation();
    void loadConversation(qint64 id);
    void sendMessage(const QString &text, const QStringList &images = {});
    void abort();

    qint64 currentConversationId() const { return m_convId; }
    QList<ChatMessage> messages() const { return m_messages; }
    bool isStreaming() const { return m_streaming; }

    void setSystemPrompt(const QString &prompt) { m_systemPrompt = prompt; }
    void setContextWindow(int tokens) { m_contextWindow = tokens; }
    void setVisionModel(const QString &model) { m_visionModel = model; }
    void setRagEnabled(bool enabled) { m_ragEnabled = enabled; }
    void setAgentEnabled(bool enabled) { m_agentEnabled = enabled; }
    bool ragEnabled() const { return m_ragEnabled; }
    bool agentEnabled() const { return m_agentEnabled; }

signals:
    void messageAdded(const ChatMessage &msg);
    void tokenReceived(const QString &delta, qint64 messageId);
    void messageFinished(qint64 messageId);
    void error(const QString &message);
    void conversationChanged(qint64 id, const QString &title);
    void streamingChanged(bool streaming);

private:
    ILLMProvider *m_provider = nullptr;
    VisionEngine *m_vision = nullptr;
    Database *m_db = nullptr;
    RagManager *m_rag = nullptr;
    AgentRouter *m_agent = nullptr;
    qint64 m_convId = 0;
    QVector<ChatMessage> m_messages;
    int m_contextWindow = 4096;
    QString m_systemPrompt;
    QString m_visionModel;
    qint64 m_pendingMsgId = 0;
    QString m_pendingContent;
    bool m_streaming = false;
    bool m_usingVision = false;
    bool m_usingAgent = false;
    bool m_waitingForRag = false;
    bool m_ragEnabled = false;
    bool m_agentEnabled = false;

    QJsonArray buildContextMessages() const;
    QJsonArray buildContextMessages(const QString &augmentedUserContent) const;
    int estimateTokens(const QString &text) const;
    void onStreamFinished();
    void onStreamError(const QString &msg);
    void onRagSearchReady(const QStringList &contextChunks, const QString &augmentedPrompt);
    void onAgentFinished(const QString &finalAnswer);
    void onAgentError(const QString &msg);
    void startLlmChat(const QJsonArray &context);
};
