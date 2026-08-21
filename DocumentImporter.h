#pragma once

#include <QObject>
#include <QString>

struct ExtractedDocument
{
    QString text;
    QString fileName;
    QString format;
    int pageCount = 0;
};

class DocumentImporter
{
public:
    static ExtractedDocument extract(const QString &filePath);

private:
    static ExtractedDocument extractText(const QString &path);
    static ExtractedDocument extractMarkdown(const QString &path);
    static ExtractedDocument extractDocx(const QString &path);
};
