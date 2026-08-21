#pragma once

#include <QWidget>
#include <QStringList>
#include "ChatMessage.h"

class QTextBrowser;
class QLabel;
class QHBoxLayout;

class MessageBubble : public QWidget
{
    Q_OBJECT
public:
    explicit MessageBubble(ChatMessage::Role role, QWidget *parent = nullptr);

    void setContent(const QString &markdown);
    void appendToken(const QString &token);
    void finalize();
    QString content() const { return m_markdown; }
    qint64 messageId() const { return m_msgId; }
    void setMessageId(qint64 id) { m_msgId = id; }
    void setImagePaths(const QStringList &paths);

protected:
    void resizeEvent(QResizeEvent *event) override;
    void showEvent(QShowEvent *event) override;

private slots:
    void flushRender();
    void flushHeightAdjust();

private:
    ChatMessage::Role m_role;
    qint64 m_msgId = 0;
    QString m_markdown;
    QStringList m_imagePaths;
    QTextBrowser *m_browser;
    QLabel *m_roleLabel;
    QHBoxLayout *m_imageLayout;
    class QTimer *m_renderTimer = nullptr;
    class QTimer *m_heightTimer = nullptr;
    bool m_pendingRender = false;
    bool m_pendingHeightAdjust = false;
    bool m_streamingDone = true;

    void setupUi();
    void renderContent();
    void adjustBrowserHeight();
    QString roleLabel() const;
    void setupImages();
};
