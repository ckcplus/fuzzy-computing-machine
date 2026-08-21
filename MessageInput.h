#pragma once

#include <QWidget>
#include <QStringList>

class QTextEdit;
class QPushButton;
class QLabel;
class QHBoxLayout;

class MessageInput : public QWidget
{
    Q_OBJECT
public:
    explicit MessageInput(QWidget *parent = nullptr);

    void setStreaming(bool streaming);
    QStringList pendingImages() const { return m_imagePaths; }
    void clearImages();

signals:
    void messageSent(const QString &text, const QStringList &images);
    void abortRequested();
    void imagesDropped(const QStringList &paths);

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private slots:
    void onSendClicked();
    void onAttachClicked();

private:
    QTextEdit *m_input;
    QPushButton *m_sendBtn;
    QPushButton *m_attachBtn;
    QLabel *m_imagePreview;
    QHBoxLayout *m_previewLayout;
    QStringList m_imagePaths;
    bool m_streaming = false;

    void setupUi();
    void refreshPreview();
};
