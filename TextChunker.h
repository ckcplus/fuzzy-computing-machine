#pragma once

#include <QString>
#include <QStringList>

struct TextChunk
{
    QString text;
    int index = 0;
    int charOffset = 0;
};

class TextChunker
{
public:
    static QList<TextChunk> chunk(const QString &text, int chunkSize = 512, int overlap = 50);

private:
    static int estimateTokens(const QString &text);
};
