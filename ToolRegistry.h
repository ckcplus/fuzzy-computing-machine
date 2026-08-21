#pragma once

#include <QObject>
#include <QHash>
#include <QJsonArray>
#include "ITool.h"

class ToolRegistry : public QObject
{
    Q_OBJECT
public:
    static ToolRegistry &instance();

    void registerTool(ITool *tool);
    ToolResult executeTool(const QString &name, const QJsonObject &params);

    QJsonArray allToolDefinitions() const;
    QStringList toolNames() const;
    QString toolDescriptions() const;

private:
    ToolRegistry(QObject *parent = nullptr);
    QHash<QString, ITool *> m_tools;
};
