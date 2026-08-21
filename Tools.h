#pragma once

#include "ITool.h"

class ToolRegistry;
class VectorStore;
class EmbeddingService;

class WeatherTool : public ITool
{
public:
    QString name() const override { return "get_weather"; }
    QString description() const override;
    QJsonObject parametersSchema() const override;
    ToolResult execute(const QJsonObject &params) override;
};

class CalculatorTool : public ITool
{
public:
    QString name() const override { return "calculator"; }
    QString description() const override;
    QJsonObject parametersSchema() const override;
    ToolResult execute(const QJsonObject &params) override;
};

class WebSearchTool : public ITool
{
public:
    QString name() const override { return "web_search"; }
    QString description() const override;
    QJsonObject parametersSchema() const override;
    ToolResult execute(const QJsonObject &params) override;
};

class CodeExecutionTool : public ITool
{
public:
    QString name() const override { return "code_execute"; }
    QString description() const override;
    QJsonObject parametersSchema() const override;
    ToolResult execute(const QJsonObject &params) override;
};

class KnowledgeSearchTool : public ITool
{
public:
    void setVectorStore(class VectorStore *store) { m_store = store; }
    void setEmbeddingService(class EmbeddingService *emb) { m_embedding = emb; }

    QString name() const override { return "knowledge_search"; }
    QString description() const override;
    QJsonObject parametersSchema() const override;
    ToolResult execute(const QJsonObject &params) override;

private:
    VectorStore *m_store = nullptr;
    EmbeddingService *m_embedding = nullptr;
};

void registerAllTools(ToolRegistry &registry,
                      VectorStore *store = nullptr,
                      EmbeddingService *emb = nullptr);
