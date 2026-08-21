#pragma once

#include <QObject>
#include <QSqlDatabase>
#include "ChatMessage.h"

class Database : public QObject
{
    Q_OBJECT
public:
    explicit Database(QObject *parent = nullptr);
    ~Database();

    bool open(const QString &path);

    qint64 createConversation(const QString &title);
    QList<QPair<qint64, QString>> conversations() const;
    void deleteConversation(qint64 id);
    QString conversationTitle(qint64 id) const;
    void renameConversation(qint64 id, const QString &title);
    void touchConversation(qint64 id);

    qint64 addMessage(qint64 convId, ChatMessage::Role role, const QString &content);
    QList<ChatMessage> messages(qint64 convId) const;

    QString setting(const QString &key, const QString &def = QString()) const;
    void setSetting(const QString &key, const QString &value);

    QSqlDatabase &database() { return m_db; }
    const QSqlDatabase &database() const { return m_db; }

private:
    QSqlDatabase m_db;
    void createTables();
};
