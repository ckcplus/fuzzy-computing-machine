#pragma once

#include <QObject>
#include <QJsonArray>
#include <QJsonObject>

class ILLMProvider : public QObject
{
    Q_OBJECT
public:
    explicit ILLMProvider(QObject *parent = nullptr) : QObject(parent) {}
    virtual ~ILLMProvider() = default;

    virtual void chat(const QJsonArray &messages, const QJsonObject &tools = {}) = 0;
    virtual void setModel(const QString &model) = 0;
    virtual QString model() const = 0;
    virtual QString baseUrl() const = 0;
    virtual void abort() = 0;

signals:
    void tokenReceived(const QString &delta);
    void toolCallsReceived(const QJsonArray &calls);
    void finished();
    void error(const QString &message);
    void connectionChecked(bool connected);
};
