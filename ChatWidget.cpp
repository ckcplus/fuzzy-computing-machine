#include "ChatWidget.h"
#include "MessageBubble.h"
#include "MessageInput.h"
#include <QScrollArea>
#include <QVBoxLayout>
#include <QLabel>
#include <QTimer>
#include <QScrollBar>

ChatWidget::ChatWidget(QWidget *parent)
    : QWidget(parent)
    , m_scrollArea(nullptr)
    , m_container(nullptr)
    , m_msgLayout(nullptr)
    , m_welcomeLabel(nullptr)
    , m_input(nullptr)
{
    setupUi();
}

void ChatWidget::setupUi()
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    m_scrollArea = new QScrollArea;
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_scrollArea->setStyleSheet(
        "QScrollArea { border: none; background: #fafbfc; }"
        "QScrollBar:vertical { width: 8px; background: none; }"
        "QScrollBar::handle:vertical { background: #c0c5cc; border-radius: 4px; min-height: 30px; }"
        "QScrollBar::handle:vertical:hover { background: #9aa1ac; }"
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }");

    m_container = new QWidget;
    m_container->setStyleSheet("background: #fafbfc;");

    m_msgLayout = new QVBoxLayout(m_container);
    m_msgLayout->setContentsMargins(0, 8, 0, 8);
    m_msgLayout->setSpacing(2);
    m_msgLayout->addStretch();

    m_welcomeLabel = new QLabel(
        "<div style='text-align:center; color:#9aa1ac; font-size:18px; padding:60px;'>"
        "开始一段新对话…<br><br>"
        "<span style='font-size:14px;'>在下方输入你的问题</span>"
        "</div>");
    m_welcomeLabel->setTextFormat(Qt::RichText);
    m_welcomeLabel->setAlignment(Qt::AlignCenter);
    int stretchIdx = m_msgLayout->count() - 1;
    m_msgLayout->insertWidget(stretchIdx, m_welcomeLabel);

    m_scrollArea->setWidget(m_container);
    layout->addWidget(m_scrollArea, 1);

    m_input = new MessageInput;
    layout->addWidget(m_input);

    connect(m_input, &MessageInput::messageSent, this, &ChatWidget::messageSent);
    connect(m_input, &MessageInput::abortRequested, this, &ChatWidget::abortRequested);
}

void ChatWidget::addMessage(const ChatMessage &msg)
{
    if (m_welcomeLabel)
        m_welcomeLabel->hide();

    auto *bubble = new MessageBubble(msg.role);
    bubble->setMessageId(msg.id);
    if (!msg.imagePaths.isEmpty())
        bubble->setImagePaths(msg.imagePaths);
    bubble->setContent(msg.content);

    int stretchIdx = m_msgLayout->count() - 1;
    m_msgLayout->insertWidget(stretchIdx, bubble);
    m_bubbles.insert(msg.id, bubble);

    scrollToBottom();
}

void ChatWidget::appendTokenToMessage(const QString &token, qint64 msgId)
{
    auto it = m_bubbles.find(msgId);
    if (it != m_bubbles.end())
        (*it)->appendToken(token);

    // 滚动到底部降频：每 100ms 一次
    if (!m_scrollPending) {
        m_scrollPending = true;
        QTimer::singleShot(100, this, [this]() {
            m_scrollPending = false;
            scrollToBottom();
        });
    }
}

void ChatWidget::finishMessage(qint64 msgId)
{
    auto it = m_bubbles.find(msgId);
    if (it != m_bubbles.end())
        (*it)->finalize();
    scrollToBottom();
}

void ChatWidget::clearMessages()
{
    for (auto *bubble : m_bubbles)
        bubble->deleteLater();
    m_bubbles.clear();

    if (m_welcomeLabel)
        m_welcomeLabel->show();
}

void ChatWidget::setStreaming(bool streaming)
{
    m_input->setStreaming(streaming);
}

void ChatWidget::scrollToBottom()
{
    QTimer::singleShot(0, this, [this]() {
        auto *bar = m_scrollArea->verticalScrollBar();
        bar->setValue(bar->maximum());
    });
}
