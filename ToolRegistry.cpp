#include "ToolRegistry.h"
#include <QJsonDocument>

ToolRegistry &ToolRegistry::instance()
{
    static ToolRegistry registry;
    return registry;
}

ToolRegistry::ToolRegistry(QObject *parent)
    : QObject(parent)
{
}

void ToolRegistry::registerTool(ITool *tool)
{
    if (tool)
        m_tools[tool->name()] = tool;
}

ToolResult ToolRegistry::executeTool(const QString &name, const QJsonObject &params)
{
    auto it = m_tools.find(name);
    if (it == m_tools.end()) {
        ToolResult r;
        r.success = false;
        r.error = "未知工具: " + name;
        return r;
    }
    return it.value()->execute(params);
}

QJsonArray ToolRegistry::allToolDefinitions() const
{
    QJsonArray arr;
    for (auto it = m_tools.begin(); it != m_tools.end(); ++it)
        arr.append(it.value()->toolDefinition());
    return arr;
}

QStringList ToolRegistry::toolNames() const
{
    return m_tools.keys();
}

QString ToolRegistry::toolDescriptions() const
{
    QStringList descs;
    for (auto it = m_tools.begin(); it != m_tools.end(); ++it) {
        descs.append(QString("- %1: %2").arg(it.key(), it.value()->description()));
    }
    return descs.join("\n");
}
