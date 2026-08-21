#include "MarkdownRenderer.h"
#include "CodeHighlighter.h"
#include <QRegularExpression>
#include <QStringList>

QString MarkdownRenderer::escapeHtml(const QString &text)
{
    QString r = text;
    r.replace('&', "&amp;");
    r.replace('<', "&lt;");
    r.replace('>', "&gt;");
    return r;
}

QString MarkdownRenderer::processInline(const QString &text)
{
    QString r = escapeHtml(text);

    r.replace(QRegularExpression(R"(`([^`]+)`)"), "<code>\\1</code>");
    r.replace(QRegularExpression(R"(\*\*(.+?)\*\*)"), "<strong>\\1</strong>");
    r.replace(QRegularExpression(R"((?<!\*)\*(?!\*)(.+?)(?<!\*)\*(?!\*))"), "<em>\\1</em>");
    r.replace(QRegularExpression(R"(\[([^\]]+)\]\(([^)]+)\))"),
              R"(<a href="\2">\1</a>)");

    return r;
}

QString MarkdownRenderer::toHtml(const QString &markdown)
{
    QStringList lines = markdown.split('\n');
    QStringList html;
    bool inCodeBlock = false;
    QString codeLang;
    QString codeContent;
    bool inList = false;
    bool inOrderedList = false;

    auto closeList = [&]() {
        if (inList) {
            html << (inOrderedList ? "</ol>" : "</ul>");
            inList = false;
        }
    };

    for (const QString &rawLine : lines) {
        QString line = rawLine;

        if (line.startsWith("```")) {
            if (inCodeBlock) {
                html << "<pre><code>"
                     << CodeHighlighter::highlight(codeContent, codeLang)
                     << "</code></pre>";
                inCodeBlock = false;
                codeContent.clear();
                codeLang.clear();
            } else {
                closeList();
                inCodeBlock = true;
                codeLang = line.mid(3).trimmed();
            }
            continue;
        }

        if (inCodeBlock) {
            if (!codeContent.isEmpty())
                codeContent += '\n';
            codeContent += rawLine;
            continue;
        }

        QString trimmed = line.trimmed();

        if (trimmed.isEmpty()) {
            closeList();
            continue;
        }

        if (trimmed.startsWith("### ")) {
            closeList();
            html << "<h3>" << processInline(trimmed.mid(4)) << "</h3>";
            continue;
        }
        if (trimmed.startsWith("## ")) {
            closeList();
            html << "<h2>" << processInline(trimmed.mid(3)) << "</h2>";
            continue;
        }
        if (trimmed.startsWith("# ")) {
            closeList();
            html << "<h1>" << processInline(trimmed.mid(2)) << "</h1>";
            continue;
        }
        if (trimmed == "---" || trimmed == "***") {
            closeList();
            html << "<hr>";
            continue;
        }
        if (trimmed.startsWith("> ")) {
            closeList();
            html << "<blockquote>" << processInline(trimmed.mid(2)) << "</blockquote>";
            continue;
        }

        if (trimmed.startsWith("- ") || trimmed.startsWith("* ")) {
            if (inList && inOrderedList) {
                html << "</ol>";
                html << "<ul>";
                inOrderedList = false;
            }
            if (!inList) {
                html << "<ul>";
                inList = true;
                inOrderedList = false;
            }
            html << "<li>" << processInline(trimmed.mid(2)) << "</li>";
            continue;
        }

        QRegularExpression olRegex(R"(^\d+\.\s)");
        auto olMatch = olRegex.match(trimmed);
        if (olMatch.hasMatch()) {
            if (inList && !inOrderedList) {
                html << "</ul>";
                html << "<ol>";
                inOrderedList = true;
            }
            if (!inList) {
                html << "<ol>";
                inList = true;
                inOrderedList = true;
            }
            html << "<li>" << processInline(trimmed.mid(olMatch.capturedLength())) << "</li>";
            continue;
        }

        closeList();
        html << "<p>" << processInline(trimmed) << "</p>";
    }

    if (inCodeBlock) {
        html << "<pre><code>"
             << CodeHighlighter::highlight(codeContent, codeLang)
             << "</code></pre>";
    }
    closeList();

    return html.join('\n');
}
