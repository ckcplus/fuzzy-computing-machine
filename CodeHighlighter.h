#pragma once

#include <QString>

class CodeHighlighter
{
public:
    static QString highlight(const QString &code, const QString &language);

private:
    static QString escapeHtml(const QString &text);
    static const QHash<QString, QStringList> &keywordMap();
};
