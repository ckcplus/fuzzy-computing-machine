#pragma once

#include <QObject>
#include <QJsonArray>
#include <QJsonObject>
#include <functional>
#include "ITool.h"

class ILLMProvider;
class ToolRegistry;

class AgentRouter : public QObject
{
    Q_OBJECT
public:
    explicit AgentRouter(QObject *parent = nullptr);

    void setProvider(ILLMProvider *provider) { m_provider = provider; }
    void setToolRegistry(ToolRegistry *registry) { m_registry = registry; }

    void execute(const QString &userQuery, const QJsonArray &contextMessages = {});
    void abort();

    bool isRunning() const { return m_running; }

signals:
    void tokenReceived(const QString &delta);
    void toolCallStarted(const QString &toolName, const QJsonObject &params);
    void toolCallFinished(const QString &toolName, const ToolResult &result);
    void finished(const QString &finalAnswer);
    void error(const QString &message);

private:
    ILLMProvider *m_provider = nullptr;
    ToolRegistry *m_registry = nullptr;
    bool m_running = false;
    int m_maxRounds = 5;

    void sendChatRequest(const QJsonArray &messages, const QJsonArray &tools);
    void parseNonStreamingResponse(const QByteArray &data, const QJsonArray &messages);
};
