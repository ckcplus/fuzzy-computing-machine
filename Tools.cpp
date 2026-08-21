#include "Tools.h"
#include "ToolRegistry.h"
#include "VectorStore.h"
#include "EmbeddingService.h"
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QUrl>
#include <QUrlQuery>
#include <QProcess>
#include <QRegularExpression>
#include <QEventLoop>

// ===================== WeatherTool =====================

QString WeatherTool::description() const
{
    return "查询指定城市的天气情况，返回温度、天气状况等信息。";
}

QJsonObject WeatherTool::parametersSchema() const
{
    QJsonObject schema;
    schema["type"] = "object";
    QJsonObject props;
    QJsonObject city;
    city["type"] = "string";
    city["description"] = "城市名称，如：北京、上海";
    props["city"] = city;
    schema["properties"] = props;
    QJsonArray required;
    required.append("city");
    schema["required"] = required;
    return schema;
}

ToolResult WeatherTool::execute(const QJsonObject &params)
{
    ToolResult r;
    QString city = params.value("city").toString().trimmed();
    if (city.isEmpty()) {
        r.success = false;
        r.error = "缺少城市参数";
        return r;
    }

    QNetworkAccessManager nam;
    QUrl url("https://wttr.in/" + QUrl::toPercentEncoding(city));
    QUrlQuery query;
    query.addQueryItem("format", "j1");
    query.addQueryItem("lang", "zh");
    url.setQuery(query);

    QNetworkRequest req(url);
    req.setHeader(QNetworkRequest::UserAgentHeader, "curl/7.0");
    req.setRawHeader("Accept", "application/json");

    QNetworkReply *reply = nam.get(req);
    QEventLoop loop;
    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    loop.exec();

    if (reply->error() != QNetworkReply::NoError) {
        r.success = false;
        r.error = "天气查询失败: " + reply->errorString();
        reply->deleteLater();
        return r;
    }

    auto doc = QJsonDocument::fromJson(reply->readAll());
    reply->deleteLater();

    if (doc.isNull()) {
        r.success = false;
        r.error = "天气数据解析失败";
        return r;
    }

    auto obj = doc.object();
    auto current = obj.value("current_condition").toArray().at(0).toObject();
    QString tempC = current.value("temp_C").toString();
    QString desc = current.value("lang_zh").toArray().at(0).toObject().value("value").toString();
    QString humidity = current.value("humidity").toString();
    QString windSpeed = current.value("windspeedKmph").toString();

    r.success = true;
    r.output = QString("【%1 天气】\n温度: %2°C\n天气: %3\n湿度: %4%\n风速: %5 km/h")
                   .arg(city, tempC, desc, humidity, windSpeed);
    return r;
}

// ===================== CalculatorTool =====================

QString CalculatorTool::description() const
{
    return "数学计算器，支持四则运算、三角函数、对数等数学表达式求值。";
}

QJsonObject CalculatorTool::parametersSchema() const
{
    QJsonObject schema;
    schema["type"] = "object";
    QJsonObject props;
    QJsonObject expr;
    expr["type"] = "string";
    expr["description"] = "数学表达式，如：2+3*4, sin(3.14), sqrt(16)";
    props["expression"] = expr;
    schema["properties"] = props;
    QJsonArray required;
    required.append("expression");
    schema["required"] = required;
    return schema;
}

ToolResult CalculatorTool::execute(const QJsonObject &params)
{
    ToolResult r;
    QString expr = params.value("expression").toString().trimmed();
    if (expr.isEmpty()) {
        r.success = false;
        r.error = "缺少表达式参数";
        return r;
    }

    QString sanitized = expr;
    sanitized.replace("sin", "qSin");
    sanitized.replace("cos", "qCos");
    sanitized.replace("tan", "qTan");
    sanitized.replace("sqrt", "qSqrt");
    sanitized.replace("pi", "M_PI");
    sanitized.replace("^", "pow");

    QRegularExpression validRegex("^[0-9+\\-*/().,qSin qCos qTan qSqrt M_PI pow ]+$");
    if (!validRegex.match(sanitized).hasMatch()) {
        r.success = false;
        r.error = "表达式包含非法字符";
        return r;
    }

    QProcess proc;
    proc.start("python", QStringList{"-c", QString("print(%1)").arg(expr)});
    proc.waitForFinished(5000);

    if (proc.exitCode() != 0) {
        r.success = false;
        r.error = "计算失败: " + QString::fromUtf8(proc.readAllStandardError()).trimmed();
        return r;
    }

    r.success = true;
    r.output = QString("计算结果: %1 = %2").arg(expr, QString::fromUtf8(proc.readAllStandardOutput()).trimmed());
    return r;
}

// ===================== WebSearchTool =====================

QString WebSearchTool::description() const
{
    return "网络搜索引擎，搜索互联网信息并返回相关结果摘要。";
}

QJsonObject WebSearchTool::parametersSchema() const
{
    QJsonObject schema;
    schema["type"] = "object";
    QJsonObject props;
    QJsonObject query;
    query["type"] = "string";
    query["description"] = "搜索关键词";
    props["query"] = query;
    schema["properties"] = props;
    QJsonArray required;
    required.append("query");
    schema["required"] = required;
    return schema;
}

ToolResult WebSearchTool::execute(const QJsonObject &params)
{
    ToolResult r;
    QString query = params.value("query").toString().trimmed();
    if (query.isEmpty()) {
        r.success = false;
        r.error = "缺少搜索关键词";
        return r;
    }

    QNetworkAccessManager nam;
    QUrl url("https://api.duckduckgo.com/");
    QUrlQuery q;
    q.addQueryItem("q", query);
    q.addQueryItem("format", "json");
    q.addQueryItem("no_html", "1");
    q.addQueryItem("skip_disambig", "1");
    url.setQuery(q);

    QNetworkRequest req(url);
    req.setHeader(QNetworkRequest::UserAgentHeader, "Mozilla/5.0");

    QNetworkReply *reply = nam.get(req);
    QEventLoop loop;
    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    loop.exec();

    if (reply->error() != QNetworkReply::NoError) {
        r.success = false;
        r.error = "搜索失败: " + reply->errorString();
        reply->deleteLater();
        return r;
    }

    auto doc = QJsonDocument::fromJson(reply->readAll());
    reply->deleteLater();

    if (doc.isNull()) {
        r.success = false;
        r.error = "搜索结果解析失败";
        return r;
    }

    auto obj = doc.object();
    QString abstract = obj.value("AbstractText").toString();
    QString heading = obj.value("Heading").toString();
    QString abstractUrl = obj.value("AbstractURL").toString();

    if (abstract.isEmpty()) {
        auto related = obj.value("RelatedTopics").toArray();
        QStringList topics;
        for (int i = 0; i < qMin(5, related.size()); ++i) {
            auto t = related.at(i).toObject();
            QString text = t.value("Text").toString();
            if (!text.isEmpty())
                topics.append(text);
        }
        if (topics.isEmpty()) {
            r.success = false;
            r.error = "未找到相关结果";
            return r;
        }
        r.success = true;
        r.output = QString("搜索「%1」结果:\n%2").arg(query, topics.join("\n"));
    } else {
        r.success = true;
        r.output = QString("搜索「%1」结果:\n%2\n%3\n来源: %4")
                       .arg(query, heading, abstract, abstractUrl);
    }
    return r;
}

// ===================== CodeExecutionTool =====================

QString CodeExecutionTool::description() const
{
    return "执行Python代码并返回输出结果。用于数据处理、计算、脚本执行等场景。";
}

QJsonObject CodeExecutionTool::parametersSchema() const
{
    QJsonObject schema;
    schema["type"] = "object";
    QJsonObject props;
    QJsonObject code;
    code["type"] = "string";
    code["description"] = "要执行的Python代码";
    props["code"] = code;
    QJsonArray required;
    required.append("code");
    schema["required"] = required;
    return schema;
}

ToolResult CodeExecutionTool::execute(const QJsonObject &params)
{
    ToolResult r;
    QString code = params.value("code").toString();
    if (code.trimmed().isEmpty()) {
        r.success = false;
        r.error = "缺少代码参数";
        return r;
    }

    QProcess proc;
    proc.start("python", QStringList{"-c", code});
    proc.waitForFinished(10000);

    QByteArray stdoutData = proc.readAllStandardOutput();
    QByteArray stderrData = proc.readAllStandardError();

    if (proc.exitCode() != 0) {
        r.success = false;
        r.error = QString::fromUtf8(stderrData).trimmed();
        return r;
    }

    r.success = true;
    r.output = QString::fromUtf8(stdoutData).trimmed();
    if (r.output.isEmpty())
        r.output = "(代码执行完成，无输出)";
    return r;
}

// ===================== KnowledgeSearchTool =====================

QString KnowledgeSearchTool::description() const
{
    return "在本地知识库中检索与查询相关的文档片段。用于回答基于私有文档的问题。";
}

QJsonObject KnowledgeSearchTool::parametersSchema() const
{
    QJsonObject schema;
    schema["type"] = "object";
    QJsonObject props;
    QJsonObject query;
    query["type"] = "string";
    query["description"] = "搜索查询文本";
    props["query"] = query;
    QJsonArray required;
    required.append("query");
    schema["required"] = required;
    return schema;
}

ToolResult KnowledgeSearchTool::execute(const QJsonObject &params)
{
    ToolResult r;
    QString query = params.value("query").toString().trimmed();
    if (query.isEmpty()) {
        r.success = false;
        r.error = "缺少查询参数";
        return r;
    }

    if (!m_store || !m_embedding) {
        r.success = false;
        r.error = "知识库未初始化";
        return r;
    }

    if (!m_store->isReady() || m_store->totalChunks() == 0) {
        r.success = false;
        r.error = "知识库为空，请先导入文档";
        return r;
    }

    QNetworkAccessManager nam;
    QJsonObject body;
    body["model"] = m_embedding->model();
    body["input"] = QJsonArray{query};

    QNetworkRequest req(QUrl(m_embedding->baseUrl() + "/api/embed"));
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    QNetworkReply *reply = nam.post(req, QJsonDocument(body).toJson(QJsonDocument::Compact));
    QEventLoop loop;
    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    loop.exec();

    if (reply->error() != QNetworkReply::NoError) {
        r.success = false;
        r.error = "向量生成失败: " + reply->errorString();
        reply->deleteLater();
        return r;
    }

    auto doc = QJsonDocument::fromJson(reply->readAll());
    reply->deleteLater();

    auto embArray = doc.object().value("embeddings").toArray();
    if (embArray.isEmpty()) {
        r.success = false;
        r.error = "向量生成返回空结果";
        return r;
    }

    auto vecJson = embArray.at(0).toArray();
    QVector<float> queryVec;
    for (const auto &v : vecJson)
        queryVec.append(static_cast<float>(v.toDouble()));

    auto results = m_store->search(queryVec, 5);
    if (results.isEmpty()) {
        r.success = false;
        r.error = "未找到相关文档";
        return r;
    }

    QStringList chunks;
    for (const auto &c : results)
        chunks.append(QString("[%1] %2").arg(c.score, 0, 'f', 3).arg(c.text.left(200)));

    r.success = true;
    r.output = QString("知识库检索结果:\n%1").arg(chunks.join("\n---\n"));
    return r;
}

// ===================== registerAllTools =====================

void registerAllTools(ToolRegistry &registry, VectorStore *store, EmbeddingService *emb)
{
    registry.registerTool(new WeatherTool);
    registry.registerTool(new CalculatorTool);
    registry.registerTool(new WebSearchTool);
    registry.registerTool(new CodeExecutionTool);

    auto *kbTool = new KnowledgeSearchTool;
    kbTool->setVectorStore(store);
    kbTool->setEmbeddingService(emb);
    registry.registerTool(kbTool);
}
