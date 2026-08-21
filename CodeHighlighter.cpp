#include "CodeHighlighter.h"
#include <QRegularExpression>
#include <QHash>

QString CodeHighlighter::escapeHtml(const QString &text)
{
    QString r = text;
    r.replace('&', "&amp;");
    r.replace('<', "&lt;");
    r.replace('>', "&gt;");
    return r;
}

const QHash<QString, QStringList> &CodeHighlighter::keywordMap()
{
    static const QHash<QString, QStringList> map = {
        {"cpp", {"int", "float", "double", "char", "void", "bool", "auto", "const",
                  "static", "class", "struct", "enum", "namespace", "using", "public",
                  "private", "protected", "if", "else", "for", "while", "do", "switch",
                  "case", "break", "continue", "return", "new", "delete", "this", "true",
                  "false", "nullptr", "template", "typename", "virtual", "override",
                  "final", "signals", "slots", "emit", "Q_OBJECT"}},
        {"python", {"def", "class", "if", "elif", "else", "for", "while", "try", "except",
                     "finally", "with", "as", "import", "from", "return", "yield", "lambda",
                     "True", "False", "None", "and", "or", "not", "in", "is", "pass", "break",
                     "continue", "global", "nonlocal", "raise", "assert", "del", "self"}},
        {"javascript", {"var", "let", "const", "function", "return", "if", "else", "for",
                         "while", "do", "switch", "case", "break", "continue", "new", "delete",
                         "this", "class", "extends", "super", "import", "export", "from",
                         "true", "false", "null", "undefined", "typeof", "instanceof",
                         "try", "catch", "finally", "throw", "async", "await"}},
        {"json", {"true", "false", "null"}},
    };
    return map;
}

QString CodeHighlighter::highlight(const QString &code, const QString &language)
{
    QString result = escapeHtml(code);

    QString lang = language.toLower().trimmed();
    if (lang == "c++" || lang == "c" || lang == "h" || lang == "hpp")
        lang = "cpp";
    if (lang == "py" || lang == "python3")
        lang = "python";
    if (lang == "js" || lang == "ts" || lang == "typescript")
        lang = "javascript";

    const auto &kwMap = keywordMap();
    if (kwMap.contains(lang)) {
        for (const QString &kw : kwMap[lang]) {
            QRegularExpression re("\\b" + QRegularExpression::escape(kw) + "\\b");
            result.replace(re, "<span style=\"color:#569cd6\">" + kw + "</span>");
        }
    }

    result.replace(QRegularExpression(R"("(?:[^"\\]|\\.)*")"),
                   R"(<span style="color:#ce9178">\0</span>)");
    result.replace(QRegularExpression(R"('(?:[^'\\]|\\.)*')"),
                   R"(<span style="color:#ce9178">\0</span>)");
    result.replace(QRegularExpression(R"(//[^\n]*)"),
                   R"(<span style="color:#6a9955">\0</span>)");
    result.replace(QRegularExpression(R"(/\*[\s\S]*?\*/)"),
                   R"(<span style="color:#6a9955">\0</span>)");
    if (lang == "python") {
        result.replace(QRegularExpression(R"(#[^\n]*)"),
                       R"(<span style="color:#6a9955">\0</span>)");
    }

    return result;
}
