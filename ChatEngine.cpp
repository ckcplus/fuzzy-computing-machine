#include "ChatEngine.h"
#include "ILLMProvider.h"
#include "VisionEngine.h"
#include "Database.h"
#include "RagManager.h"
#include "AgentRouter.h"
#include "VectorStore.h"
#include <QJsonArray>
#include <QJsonObject>
#include <QDateTime>

ChatEngine::ChatEngine(QObject *parent)
    : QObject(parent)
    , m_systemPrompt(QStringLiteral(
          "你是一个智能AI助手，能够帮助用户回答问题和完成任务。请用中文回复。"))
{
}

void ChatEngine::setProvider(ILLMProvider *provider)
{
    if (m_provider)
        disconnect(m_provider, nullptr, this, nullptr);
    m_provider = provider;
    if (!m_provider)
        return;

    connect(m_provider, &ILLMProvider::tokenReceived, this, [this](const QString &delta) {
        m_pendingContent += delta;
        emit tokenReceived(delta, m_pendingMsgId);
    });

    connect(m_provider, &ILLMProvider::finished, this, &ChatEngine::onStreamFinished);
    connect(m_provider, &ILLMProvider::error, this, &ChatEngine::onStreamError);
}

void ChatEngine::setVisionEngine(VisionEngine *vision)
{
    if (m_vision)
        disconnect(m_vision, nullptr, this, nullptr);
    m_vision = vision;
    if (!m_vision)
        return;

    connect(m_vision, &VisionEngine::tokenReceived, this, [this](const QString &delta) {
        m_pendingContent += delta;
        emit tokenReceived(delta, m_pendingMsgId);
    });

    connect(m_vision, &VisionEngine::finished, this, &ChatEngine::onStreamFinished);
    connect(m_vision, &VisionEngine::error, this, &ChatEngine::onStreamError);
}

void ChatEngine::setDatabase(Database *db)
{
    m_db = db;
}

void ChatEngine::setRagManager(RagManager *rag)
{
    if (m_rag)
        disconnect(m_rag, nullptr, this, nullptr);
    m_rag = rag;
    if (!m_rag)
        return;

    connect(m_rag, &RagManager::searchReady,
            this, &ChatEngine::onRagSearchReady);
}

void ChatEngine::setAgentRouter(AgentRouter *agent)
{
    if (m_agent)
        disconnect(m_agent, nullptr, this, nullptr);
    m_agent = agent;
    if (!m_agent)
        return;

    connect(m_agent, &AgentRouter::finished, this, &ChatEngine::onAgentFinished);
    connect(m_agent, &AgentRouter::error, this, &ChatEngine::onAgentError);
}

void ChatEngine::startNewConversation()
{
    if (m_streaming)
        abort();
    m_messages.clear();
    m_convId = 0;
    emit conversationChanged(0, QString());
}

void ChatEngine::loadConversation(qint64 id)
{
    if (m_streaming)
        abort();
    m_messages.clear();
    m_convId = id;

    if (m_db) {
        auto msgs = m_db->messages(id);
        for (const auto &msg : msgs) {
            m_messages.append(msg);
            emit messageAdded(msg);
        }
        QString title = m_db->conversationTitle(id);
        emit conversationChanged(id, title);
    }
}

void ChatEngine::sendMessage(const QString &text, const QStringList &images)
{
    if (m_streaming || (text.trimmed().isEmpty() && images.isEmpty()))
        return;
    if (!m_provider)
        return;

    if (m_convId == 0 && m_db) {
        m_convId = m_db->createConversation("新对话");
    }

    ChatMessage userMsg;
    userMsg.role = ChatMessage::User;
    userMsg.content = text;
    userMsg.imagePaths = images;
    userMsg.conversationId = m_convId;
    userMsg.timestamp = QDateTime::currentDateTime();

    if (m_db && m_convId > 0) {
        userMsg.id = m_db->addMessage(m_convId, ChatMessage::User, text);
        if (m_messages.isEmpty()) {
            QString title = text.left(30).trimmed();
            if (title.isEmpty() && !images.isEmpty())
                title = "图片对话";
            if (title.isEmpty())
                title = "新对话";
            m_db->renameConversation(m_convId, title);
            emit conversationChanged(m_convId, title);
        }
    }
    m_messages.append(userMsg);
    emit messageAdded(userMsg);

    ChatMessage asstMsg;
    asstMsg.role = ChatMessage::Assistant;
    asstMsg.content = QString();
    asstMsg.conversationId = m_convId;
    asstMsg.id = QDateTime::currentMSecsSinceEpoch();
    m_pendingMsgId = asstMsg.id;
    m_pendingContent.clear();
    m_usingVision = !images.isEmpty();
    m_usingAgent = false;
    m_waitingForRag = false;
    emit messageAdded(asstMsg);

    m_streaming = true;
    emit streamingChanged(true);

    if (m_usingVision && m_vision) {
        QString question = text.trimmed().isEmpty()
            ? "请描述这张图片的内容。"
            : text;
        auto context = buildContextMessages();
        m_vision->analyzeImage(images.first(), question, context);
    } else if (m_agentEnabled && m_agent) {
        m_usingAgent = true;
        auto context = buildContextMessages();
        m_agent->execute(text, context);
    } else if (m_ragEnabled && m_rag && m_rag->isReady() && m_rag->hasDocuments()) {
        m_waitingForRag = true;
        m_rag->searchAndAugment(text);
    } else {
        auto context = buildContextMessages();
        startLlmChat(context);
    }
}

void ChatEngine::onRagSearchReady(const QStringList &contextChunks, const QString &augmentedPrompt)
{
    if (!m_waitingForRag)
        return;
    m_waitingForRag = false;

    auto context = buildContextMessages(augmentedPrompt);
    startLlmChat(context);
}

void ChatEngine::onAgentFinished(const QString &finalAnswer)
{
    if (!m_usingAgent)
        return;

    m_pendingContent = finalAnswer;
    emit tokenReceived(finalAnswer, m_pendingMsgId);
    onStreamFinished();
}

void ChatEngine::onAgentError(const QString &msg)
{
    m_usingAgent = false;
    onStreamError(msg);
}

void ChatEngine::startLlmChat(const QJsonArray &context)
{
    if (m_provider)
        m_provider->chat(context);
    else
        onStreamError("LLM provider 未初始化");
}

void ChatEngine::abort()
{
    if (m_provider)
        m_provider->abort();
    if (m_vision)
        m_vision->abort();
    if (m_agent)
        m_agent->abort();

    m_waitingForRag = false;
    m_usingAgent = false;

    if (m_db && m_convId > 0 && !m_pendingContent.isEmpty()) {
        qint64 dbId = m_db->addMessage(m_convId, ChatMessage::Assistant, m_pendingContent);
        for (auto &msg : m_messages) {
            if (msg.id == m_pendingMsgId) {
                msg.id = dbId;
                msg.content = m_pendingContent;
                break;
            }
        }
    }

    emit messageFinished(m_pendingMsgId);
    m_pendingMsgId = 0;
    m_pendingContent.clear();
    m_streaming = false;
    m_usingVision = false;
    emit streamingChanged(false);
}

void ChatEngine::onStreamFinished()
{
    if (!m_streaming)
        return;

    if (m_db && m_convId > 0 && !m_pendingContent.isEmpty()) {
        qint64 dbId = m_db->addMessage(m_convId, ChatMessage::Assistant, m_pendingContent);
        for (auto &msg : m_messages) {
            if (msg.id == m_pendingMsgId) {
                msg.id = dbId;
                msg.content = m_pendingContent;
                break;
            }
        }
    }
    emit messageFinished(m_pendingMsgId);
    m_pendingMsgId = 0;
    m_pendingContent.clear();
    m_streaming = false;
    m_usingVision = false;
    m_usingAgent = false;
    m_waitingForRag = false;
    emit streamingChanged(false);
}

void ChatEngine::onStreamError(const QString &msg)
{
    if (!m_streaming)
        return;

    m_pendingMsgId = 0;
    m_pendingContent.clear();
    m_streaming = false;
    m_usingVision = false;
    m_usingAgent = false;
    m_waitingForRag = false;
    emit streamingChanged(false);
    emit error(msg);
}

QJsonArray ChatEngine::buildContextMessages() const
{
    return buildContextMessages(QString());
}

QJsonArray ChatEngine::buildContextMessages(const QString &augmentedUserContent) const
{
    QJsonArray arr;

    if (!m_systemPrompt.isEmpty()) {
        QJsonObject sys;
        sys["role"] = "system";
        sys["content"] = m_systemPrompt;
        arr.append(sys);
    }

    QVector<ChatMessage> msgs = m_messages;
    int totalTokens = 0;
    for (const auto &m : msgs)
        totalTokens += estimateTokens(m.content);

    int startIdx = 0;
    while (totalTokens > m_contextWindow && startIdx < msgs.size() - 1) {
        totalTokens -= estimateTokens(msgs[startIdx].content);
        startIdx++;
    }

    for (int i = startIdx; i < msgs.size(); ++i) {
        if (msgs[i].content.isEmpty() && msgs[i].role == ChatMessage::Assistant)
            continue;

        if (i == msgs.size() - 1 && msgs[i].role == ChatMessage::User
            && !augmentedUserContent.isEmpty()) {
            QJsonObject msg;
            msg["role"] = "user";
            msg["content"] = augmentedUserContent;
            arr.append(msg);
        } else {
            QJsonObject msg;
            msg["role"] = ChatMessage::roleToString(msgs[i].role);
            msg["content"] = msgs[i].content;
            arr.append(msg);
        }
    }

    return arr;
}

int ChatEngine::estimateTokens(const QString &text) const
{
    return static_cast<int>(text.size() * 1.2);
}
