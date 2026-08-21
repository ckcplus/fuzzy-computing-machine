#include "TextChunker.h"
#include <QRegularExpression>

int TextChunker::estimateTokens(const QString &text)
{
    return static_cast<int>(text.size() * 1.2);
}

QList<TextChunk> TextChunker::chunk(const QString &text, int chunkSize, int overlap)
{
    QList<TextChunk> chunks;

    QStringList paragraphs = text.split(
        QRegularExpression(R"(\n\s*\n)"), Qt::SkipEmptyParts);

    QString current;
    int currentStart = 0;
    int charOffset = 0;
    int idx = 0;

    for (const QString &para : paragraphs) {
        QString trimmed = para.trimmed();
        if (trimmed.isEmpty())
            continue;

        if (estimateTokens(current) + estimateTokens(trimmed) > chunkSize
            && !current.isEmpty()) {
            TextChunk c;
            c.text = current.trimmed();
            c.index = idx++;
            c.charOffset = currentStart;
            chunks.append(c);

            int overlapChars = 0;
            int tokenEst = 0;
            for (int i = current.length() - 1; i >= 0 && tokenEst < overlap; --i) {
                overlapChars++;
                tokenEst = static_cast<int>((current.length() - i) * 1.2);
            }
            current = current.right(overlapChars) + "\n\n" + trimmed;
            currentStart = charOffset + current.length() - overlapChars - trimmed.length() - 2;
        } else {
            if (current.isEmpty())
                currentStart = charOffset;
            if (!current.isEmpty())
                current += "\n\n";
            current += trimmed;
        }

        charOffset += para.length() + 2;
    }

    if (!current.trimmed().isEmpty()) {
        TextChunk c;
        c.text = current.trimmed();
        c.index = idx;
        c.charOffset = currentStart;
        chunks.append(c);
    }

    return chunks;
}
