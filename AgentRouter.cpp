#include "AgentRouter.h"
#include "ILLMProvider.h"
#include "ToolRegistry.h"
#include "ITool.h"
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QUrl>
#include <QEventLoop>
#include <QDebug>

AgentRouter::AgentRouter(QObject *parent)
    : QObject(parent)
{
}

void AgentRouter::execute(const QString &userQuery, const QJsonArray &contextMessages)
{
    if (m_running || !m_provider || !m_registry)
        return;

    m_running = true;

    QJsonArray messages = contextMessages;

    QJsonObject userMsg;
    userMsg["role"] = "user";
    userMsg["content"] = userQuery;
    messages.append(userMsg);

    QJsonArray tools = m_registry->allToolDefinitions();

    sendChatRequest(messages, tools);
}

void AgentRouter::sendChatRequest(const QJsonArray &messages, const QJsonArray &tools)
{
    QJsonObject body;
    body["model"] = m_provider->model();
    body["messages"] = messages;
    body["tools"] = tools;
    body["stream"] = false;

    QNetworkAccessManager nam;
    QNetworkRequest req(QUrl(m_provider->baseUrl() + "/api/chat"));
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    QNetworkReply *reply = nam.post(req, QJsonDocument(body).toJson(QJsonDocument::Compact));

    QEventLoop loop;
    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    loop.exec();

    if (reply->error() != QNetworkReply::NoError) {
        emit error("Agent 请求失败: " + reply->errorString());
        reply->deleteLater();
        m_running = false;
        return;
    }

    QByteArray data = reply->readAll();
    reply->deleteLater();

    parseNonStreamingResponse(data, messages);
}

void AgentRouter::parseNonStreamingResponse(const QByteArray &data, const QJsonArray &messages)
{
    auto doc = QJsonDocument::fromJson(data);
    if (doc.isNull()) {
        emit error("Agent 响应解析失败");
        m_running = false;
        return;
    }

    auto obj = doc.object();
    auto msgObj = obj.value("message").toObject();
    QString content = msgObj.value("content").toString();
    auto toolCalls = msgObj.value("tool_calls").toArray();

    if (toolCalls.isEmpty()) {
        emit finished(content);
        m_running = false;
        return;
    }

    QJsonArray updatedMessages = messages;

    QJsonObject assistantMsg;
    assistantMsg["role"] = "assistant";
    assistantMsg["content"] = content;
    assistantMsg["tool_calls"] = toolCalls;
    updatedMessages.append(assistantMsg);

    for (const auto &tc : toolCalls) {
        auto call = tc.toObject();
        auto fn = call.value("function").toObject();
        QString toolName = fn.value("name").toString();
        QString argsStr = fn.value("arguments").toString();
        QJsonObject params = QJsonDocument::fromJson(argsStr.toUtf8()).object();

        emit toolCallStarted(toolName, params);

        ToolResult result = m_registry->executeTool(toolName, params);

        emit toolCallFinished(toolName, result);

        QJsonObject toolMsg;
        toolMsg["role"] = "tool";
        toolMsg["content"] = result.success ? result.output : result.error;

        if (call.contains("id"))
            toolMsg["tool_call_id"] = call.value("id");
        else
            toolMsg["tool_call_id"] = toolName;

        updatedMessages.append(toolMsg);
    }

    if (m_maxRounds > 0) {
        m_maxRounds--;
        QJsonArray emptyTools;
        sendChatRequest(updatedMessages, m_registry->allToolDefinitions());
    } else {
        emit finished(content.isEmpty() ? "已达到最大工具调用轮数。" : content);
        m_running = false;
    }
}

void AgentRouter::abort()
{
    m_running = false;
    m_maxRounds = 5;
}
