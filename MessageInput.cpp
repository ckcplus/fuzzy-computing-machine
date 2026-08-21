#include "MessageInput.h"
#include <QTextEdit>
#include <QPushButton>
#include <QLabel>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QFileDialog>
#include <QKeyEvent>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QMimeData>
#include <QUrl>
#include <QPixmap>
#include <QImage>

MessageInput::MessageInput(QWidget *parent)
    : QWidget(parent)
    , m_streaming(false)
{
    setupUi();
}

void MessageInput::setupUi()
{
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(12, 4, 12, 8);
    mainLayout->setSpacing(4);

    m_previewLayout = new QHBoxLayout;
    m_previewLayout->setSpacing(6);
    m_imagePreview = new QLabel;
    m_imagePreview->setStyleSheet("color: #5a6577; font-size: 12px;");
    m_imagePreview->hide();
    m_previewLayout->addWidget(m_imagePreview);
    m_previewLayout->addStretch();
    mainLayout->addLayout(m_previewLayout);

    auto *inputRow = new QHBoxLayout;
    inputRow->setSpacing(8);

    m_attachBtn = new QPushButton("+");
    m_attachBtn->setFixedSize(36, 36);
    m_attachBtn->setCursor(Qt::PointingHandCursor);
    m_attachBtn->setToolTip("添加图片");
    m_attachBtn->setStyleSheet(
        "QPushButton { background: #e8eefb; color: #2b5fd9; border: 1px solid #c5d4f0; "
        "border-radius: 6px; font-size: 20px; font-weight: bold; }"
        "QPushButton:hover { background: #d0e0fa; }");

    m_input = new QTextEdit;
    m_input->setPlaceholderText("输入消息，Enter 发送，Shift+Enter 换行…");
    m_input->setAcceptDrops(false);
    m_input->setFixedHeight(72);
    m_input->setStyleSheet(
        "QTextEdit { background: #ffffff; border: 1px solid #dde2e8; "
        "border-radius: 8px; padding: 8px; font-size: 14px; }"
        "QTextEdit:focus { border-color: #2b5fd9; }");
    m_input->installEventFilter(this);

    m_sendBtn = new QPushButton("发送");
    m_sendBtn->setFixedSize(72, 72);
    m_sendBtn->setCursor(Qt::PointingHandCursor);
    m_sendBtn->setStyleSheet(
        "QPushButton { background: #2b5fd9; color: white; border: none; "
        "border-radius: 8px; font-size: 15px; font-weight: bold; }"
        "QPushButton:hover { background: #1e4fb8; }"
        "QPushButton:pressed { background: #1a44a0; }");

    inputRow->addWidget(m_attachBtn);
    inputRow->addWidget(m_input);
    inputRow->addWidget(m_sendBtn);
    mainLayout->addLayout(inputRow);

    connect(m_sendBtn, &QPushButton::clicked, this, &MessageInput::onSendClicked);
    connect(m_attachBtn, &QPushButton::clicked, this, &MessageInput::onAttachClicked);
}

void MessageInput::setStreaming(bool streaming)
{
    m_streaming = streaming;
    m_sendBtn->setText(streaming ? "停止" : "发送");
    m_sendBtn->setStyleSheet(
        streaming
            ? "QPushButton { background: #dc2626; color: white; border: none; "
              "border-radius: 8px; font-size: 15px; font-weight: bold; }"
              "QPushButton:hover { background: #b91c1c; }"
            : "QPushButton { background: #2b5fd9; color: white; border: none; "
              "border-radius: 8px; font-size: 15px; font-weight: bold; }"
              "QPushButton:hover { background: #1e4fb8; }");
    m_input->setEnabled(!streaming);
    m_attachBtn->setEnabled(!streaming);
}

void MessageInput::clearImages()
{
    m_imagePaths.clear();
    refreshPreview();
}

void MessageInput::refreshPreview()
{
    if (m_imagePaths.isEmpty()) {
        m_imagePreview->hide();
        return;
    }
    QString text = QString("📎 已选 %1 张图片").arg(m_imagePaths.size());
    if (m_imagePaths.size() == 1) {
        QPixmap pix(m_imagePaths.first());
        if (!pix.isNull()) {
            pix = pix.scaledToHeight(40, Qt::SmoothTransformation);
            m_imagePreview->setPixmap(pix);
            m_imagePreview->setToolTip(m_imagePaths.first());
            m_imagePreview->show();
            return;
        }
    }
    m_imagePreview->setText(text);
    m_imagePreview->show();
}

void MessageInput::onAttachClicked()
{
    auto paths = QFileDialog::getOpenFileNames(
        this, "选择图片", QString(),
        "图片 (*.png *.jpg *.jpeg *.bmp *.gif *.webp)");
    if (paths.isEmpty())
        return;
    m_imagePaths.append(paths);
    refreshPreview();
}

bool MessageInput::eventFilter(QObject *obj, QEvent *event)
{
    if (obj == m_input && event->type() == QEvent::KeyPress) {
        auto *e = static_cast<QKeyEvent *>(event);
        if ((e->key() == Qt::Key_Return || e->key() == Qt::Key_Enter)
            && !(e->modifiers() & Qt::ShiftModifier)) {
            onSendClicked();
            return true;
        }
    }
    return QWidget::eventFilter(obj, event);
}

void MessageInput::onSendClicked()
{
    if (m_streaming) {
        emit abortRequested();
        return;
    }
    QString text = m_input->toPlainText().trimmed();
    if (text.isEmpty() && m_imagePaths.isEmpty())
        return;
    emit messageSent(text, m_imagePaths);
    m_input->clear();
    clearImages();
}

void MessageInput::dragEnterEvent(QDragEnterEvent *event)
{
    if (event->mimeData()->hasUrls())
        event->acceptProposedAction();
}

void MessageInput::dropEvent(QDropEvent *event)
{
    QStringList paths;
    for (const QUrl &url : event->mimeData()->urls()) {
        QString path = url.toLocalFile();
        if (!path.isEmpty()) {
            QString suffix = QFileInfo(path).suffix().toLower();
            if (suffix == "png" || suffix == "jpg" || suffix == "jpeg"
                || suffix == "bmp" || suffix == "gif" || suffix == "webp")
                paths.append(path);
        }
    }
    if (!paths.isEmpty()) {
        m_imagePaths.append(paths);
        refreshPreview();
        event->acceptProposedAction();
    }
}
