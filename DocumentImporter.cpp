#include "DocumentImporter.h"
#include <QFile>
#include <QFileInfo>
#include <QTextStream>
#include <QXmlStreamReader>
#include <QDir>
#include <QTemporaryDir>
#include <QProcess>
#include <QDebug>

ExtractedDocument DocumentImporter::extract(const QString &filePath)
{
    QString suffix = QFileInfo(filePath).suffix().toLower();

    if (suffix == "txt")
        return extractText(filePath);
    if (suffix == "md" || suffix == "markdown")
        return extractMarkdown(filePath);
    if (suffix == "docx")
        return extractDocx(filePath);

    ExtractedDocument doc;
    doc.fileName = QFileInfo(filePath).fileName();
    doc.format = suffix;
    doc.text = "不支持的文件格式: " + suffix;
    return doc;
}

ExtractedDocument DocumentImporter::extractText(const QString &path)
{
    ExtractedDocument doc;
    doc.fileName = QFileInfo(path).fileName();
    doc.format = "txt";

    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        doc.text = "无法打开文件: " + path;
        return doc;
    }
    QTextStream in(&f);
    in.setAutoDetectUnicode(true);
    doc.text = in.readAll();
    return doc;
}

ExtractedDocument DocumentImporter::extractMarkdown(const QString &path)
{
    ExtractedDocument doc = extractText(path);
    doc.format = "markdown";
    return doc;
}

ExtractedDocument DocumentImporter::extractDocx(const QString &path)
{
    ExtractedDocument doc;
    doc.fileName = QFileInfo(path).fileName();
    doc.format = "docx";

    QTemporaryDir tmpDir;
    if (!tmpDir.isValid()) {
        doc.text = "无法创建临时目录";
        return doc;
    }

    QProcess unzip;
    unzip.setWorkingDirectory(tmpDir.path());
    unzip.start("powershell", QStringList{
        "-NoProfile", "-Command",
        QString("Expand-Archive -Path '%1' -DestinationPath '%2' -Force")
            .arg(path, tmpDir.path())
    });
    unzip.waitForFinished(30000);
    if (unzip.exitCode() != 0) {
        doc.text = "无法解压 DOCX: " + unzip.readAllStandardError();
        return doc;
    }

    QString docXmlPath = tmpDir.filePath("word/document.xml");
    QFile f(docXmlPath);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        doc.text = "无法读取 document.xml";
        return doc;
    }

    QXmlStreamReader xml(&f);
    QString text;
    bool inParagraph = false;

    while (!xml.atEnd()) {
        xml.readNext();
        if (xml.tokenType() == QXmlStreamReader::StartElement) {
            if (xml.name() == QLatin1String("p"))
                inParagraph = true;
            else if (xml.name() == QLatin1String("t") && inParagraph)
                text += xml.readElementText();
            else if (xml.name() == QLatin1String("br") || xml.name() == QLatin1String("tab"))
                text += " ";
        } else if (xml.tokenType() == QXmlStreamReader::EndElement) {
            if (xml.name() == QLatin1String("p")) {
                inParagraph = false;
                text += "\n";
            }
        }
    }

    doc.text = text.trimmed();
    return doc;
}
