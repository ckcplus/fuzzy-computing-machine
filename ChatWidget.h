#pragma once

#include <QWidget>
#include <QHash>
#include "ChatMessage.h"

class QScrollArea;
class QVBoxLayout;
class QLabel;
class MessageInput;
class MessageBubble;

class ChatWidget : public QWidget
{
    Q_OBJECT
public:
    explicit ChatWidget(QWidget *parent = nullptr);

    void addMessage(const ChatMessage &msg);
    void appendTokenToMessage(const QString &token, qint64 msgId);
    void finishMessage(qint64 msgId);
    void clearMessages();
    void setStreaming(bool streaming);

signals:
    void messageSent(const QString &text, const QStringList &images);
    void abortRequested();

private:
    QScrollArea *m_scrollArea;
    QWidget *m_container;
    QVBoxLayout *m_msgLayout;
    QLabel *m_welcomeLabel;
    MessageInput *m_input;
    QHash<qint64, MessageBubble *> m_bubbles;
    bool m_scrollPending = false;

    void setupUi();
    void scrollToBottom();
};
