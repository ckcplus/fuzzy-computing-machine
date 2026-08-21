#pragma once

#include <QString>

class MarkdownRenderer
{
public:
    static QString toHtml(const QString &markdown);

private:
    static QString escapeHtml(const QString &text);
    static QString processInline(const QString &text);
};
