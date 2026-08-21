#include "MessageBubble.h"
#include "MarkdownRenderer.h"
#include <QTextBrowser>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QResizeEvent>
#include <QShowEvent>
#include <QTimer>
#include <QDateTime>
#include <QPixmap>
#include <QImage>

static const char *kUserBg = "#e8eefb";
static const char *kAssistantBg = "#f1f4f8";
static const char *kDocCss =
    "h1 { font-size: 1.3em; font-weight: bold; margin: 0.4em 0; }"
    "h2 { font-size: 1.15em; font-weight: bold; margin: 0.4em 0; }"
    "h3 { font-size: 1.05em; font-weight: bold; margin: 0.3em 0; }"
    "pre { background: #1e2533; color: #e6e9ef; padding: 8px; border-radius: 4px; "
    "      font-family: Consolas, 'Courier New', monospace; font-size: 13px; }"
    "code { background: #dde2e8; padding: 1px 4px; border-radius: 3px; "
    "       font-family: Consolas, 'Courier New', monospace; font-size: 13px; }"
    "pre code { background: none; padding: 0; }"
    "blockquote { border-left: 3px solid #ccc; margin-left: 8px; "
    "             padding-left: 8px; color: #5a6577; }"
    "a { color: #2b5fd9; }"
    "p { margin: 0.3em 0; }"
    "ul, ol { margin: 0.3em 0; padding-left: 1.5em; }"
    "hr { border: none; border-top: 1px solid #ccc; }";

MessageBubble::MessageBubble(ChatMessage::Role role, QWidget *parent)
    : QWidget(parent)
    , m_role(role)
    , m_browser(nullptr)
    , m_roleLabel(nullptr)
    , m_imageLayout(nullptr)
{
    setupUi();
}

void MessageBubble::setupUi()
{
    auto *outer = new QHBoxLayout(this);
    outer->setContentsMargins(12, 4, 12, 4);

    auto *bubble = new QWidget;
    bubble->setMaximumWidth(680);
    bubble->setObjectName(m_role == ChatMessage::User ? "userBubble" : "assistantBubble");
    bubble->setStyleSheet(
        m_role == ChatMessage::User
            ? QString("#userBubble { background: %1; border-radius: 10px; }").arg(kUserBg)
            : QString("#assistantBubble { background: %1; border-radius: 10px; }").arg(kAssistantBg));

    auto *layout = new QVBoxLayout(bubble);
    layout->setContentsMargins(14, 8, 14, 10);
    layout->setSpacing(4);

    m_roleLabel = new QLabel(roleLabel());
    m_roleLabel->setStyleSheet("color: #5a6577; font-size: 12px; font-weight: bold;");
    layout->addWidget(m_roleLabel);

    m_imageLayout = new QHBoxLayout;
    m_imageLayout->setSpacing(6);
    layout->addLayout(m_imageLayout);

    m_browser = new QTextBrowser;
    m_browser->setOpenExternalLinks(true);
    m_browser->setFrameStyle(QFrame::NoFrame);
    m_browser->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_browser->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_browser->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Minimum);
    m_browser->setStyleSheet(
        "QTextBrowser { background: transparent; border: none; }");
    m_browser->document()->setDefaultStyleSheet(kDocCss);
    layout->addWidget(m_browser);

    if (m_role == ChatMessage::User) {
        outer->addStretch();
        outer->addWidget(bubble);
    } else {
        outer->addWidget(bubble);
        outer->addStretch();
    }
}

void MessageBubble::setImagePaths(const QStringList &paths)
{
    m_imagePaths = paths;
    setupImages();
}

void MessageBubble::setupImages()
{
    QLayoutItem *item;
    while ((item = m_imageLayout->takeAt(0)) != nullptr) {
        if (item->widget())
            item->widget()->deleteLater();
        delete item;
    }

    for (const QString &path : m_imagePaths) {
        auto *label = new QLabel;
        QPixmap pix(path);
        if (!pix.isNull()) {
            pix = pix.scaled(120, 120, Qt::KeepAspectRatio, Qt::SmoothTransformation);
            label->setPixmap(pix);
            label->setStyleSheet("border: 1px solid #dde2e8; border-radius: 6px; padding: 2px;");
            m_imageLayout->addWidget(label);
        }
    }
    m_imageLayout->addStretch();
}

void MessageBubble::setContent(const QString &markdown)
{
    m_markdown = markdown;
    m_pendingRender = false;
    m_streamingDone = true;
    renderContent();
    adjustBrowserHeight();
}

void MessageBubble::appendToken(const QString &token)
{
    m_markdown += token;
    m_streamingDone = false;

    // 自适应节流：文本越长，刷新间隔越大，避免长消息卡死
    if (!m_pendingRender) {
        m_pendingRender = true;
        if (!m_renderTimer) {
            m_renderTimer = new QTimer(this);
            m_renderTimer->setSingleShot(true);
            connect(m_renderTimer, &QTimer::timeout, this, &MessageBubble::flushRender);
        }
        int len = m_markdown.size();
        int interval = len < 500 ? 40 : (len < 2000 ? 70 : (len < 5000 ? 100 : 150));
        m_renderTimer->setInterval(interval);
        m_renderTimer->start();
    }
}

void MessageBubble::finalize()
{
    m_streamingDone = true;
    if (m_pendingRender) {
        m_pendingRender = false;
        if (m_renderTimer)
            m_renderTimer->stop();
        renderContent();
    }
    if (m_pendingHeightAdjust) {
        m_pendingHeightAdjust = false;
        if (m_heightTimer)
            m_heightTimer->stop();
    }
    adjustBrowserHeight();
}

void MessageBubble::flushRender()
{
    m_pendingRender = false;
    renderContent();

    // 流式过程中高度调整降频：每 200ms 一次，避免布局风暴
    if (!m_pendingHeightAdjust) {
        m_pendingHeightAdjust = true;
        if (!m_heightTimer) {
            m_heightTimer = new QTimer(this);
            m_heightTimer->setSingleShot(true);
            m_heightTimer->setInterval(200);
            connect(m_heightTimer, &QTimer::timeout, this, &MessageBubble::flushHeightAdjust);
        }
        m_heightTimer->start();
    }
}

void MessageBubble::flushHeightAdjust()
{
    m_pendingHeightAdjust = false;
    if (!m_streamingDone)
        adjustBrowserHeight();
}

void MessageBubble::renderContent()
{
    QString md = m_markdown;
    if (md.isEmpty() && m_role == ChatMessage::Assistant && m_imagePaths.isEmpty())
        md = "正在生成回复…";

    m_browser->setHtml(MarkdownRenderer::toHtml(md));
    if (m_streamingDone)
        adjustBrowserHeight();
}

void MessageBubble::adjustBrowserHeight()
{
    int w = m_browser->viewport()->width();
    if (w <= 0)
        return;
    m_browser->document()->setTextWidth(w);
    int h = static_cast<int>(m_browser->document()->size().height()) + 4;
    m_browser->setFixedHeight(h);
}

void MessageBubble::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    adjustBrowserHeight();
}

void MessageBubble::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    QTimer::singleShot(0, this, [this]() { adjustBrowserHeight(); });
}

QString MessageBubble::roleLabel() const
{
    return m_role == ChatMessage::User ? "你" : "AI 助手";
}
