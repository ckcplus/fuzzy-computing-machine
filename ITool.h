#pragma once

#include <QObject>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonDocument>
#include <QString>

struct ToolResult
{
    bool success = false;
    QString output;
    QString error;
    QJsonObject data;

    QString toJson() const
    {
        QJsonObject obj;
        obj["success"] = success;
        obj["output"] = output;
        if (!error.isEmpty())
            obj["error"] = error;
        return QString(QJsonDocument(obj).toJson(QJsonDocument::Compact));
    }
};

class ITool
{
public:
    virtual ~ITool() = default;

    virtual QString name() const = 0;
    virtual QString description() const = 0;
    virtual QJsonObject parametersSchema() const = 0;

    virtual ToolResult execute(const QJsonObject &params) = 0;

    QJsonObject toolDefinition() const
    {
        QJsonObject def;
        def["type"] = "function";
        QJsonObject fn;
        fn["name"] = name();
        fn["description"] = description();
        fn["parameters"] = parametersSchema();
        def["function"] = fn;
        return def;
    }
};
