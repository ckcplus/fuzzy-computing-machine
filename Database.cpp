#include "Database.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QDebug>

Database::Database(QObject *parent)
    : QObject(parent)
{
}

Database::~Database()
{
    if (m_db.isOpen())
        m_db.close();
}

bool Database::open(const QString &path)
{
    if (m_db.isOpen())
        m_db.close();

    m_db = QSqlDatabase::addDatabase("QSQLITE");
    m_db.setDatabaseName(path);

    if (!m_db.open()) {
        qWarning() << "Database open failed:" << m_db.lastError().text();
        return false;
    }

    QSqlQuery pragma(m_db);
    pragma.exec("PRAGMA journal_mode=WAL");
    pragma.exec("PRAGMA busy_timeout=5000");
    pragma.exec("PRAGMA foreign_keys=ON");

    createTables();
    return true;
}

void Database::createTables()
{
    QSqlQuery q(m_db);
    q.exec("CREATE TABLE IF NOT EXISTS conversations ("
           "id INTEGER PRIMARY KEY AUTOINCREMENT, "
           "title TEXT NOT NULL DEFAULT '新对话', "
           "model TEXT, "
           "created_at DATETIME DEFAULT CURRENT_TIMESTAMP, "
           "updated_at DATETIME DEFAULT CURRENT_TIMESTAMP)");

    q.exec("CREATE TABLE IF NOT EXISTS messages ("
           "id INTEGER PRIMARY KEY AUTOINCREMENT, "
           "conversation_id INTEGER NOT NULL, "
           "role TEXT NOT NULL, "
           "content TEXT NOT NULL, "
           "created_at DATETIME DEFAULT CURRENT_TIMESTAMP, "
           "FOREIGN KEY(conversation_id) REFERENCES conversations(id) ON DELETE CASCADE)");

    q.exec("CREATE TABLE IF NOT EXISTS settings ("
           "key TEXT PRIMARY KEY, "
           "value TEXT)");

    q.exec("CREATE INDEX IF NOT EXISTS idx_messages_conv ON messages(conversation_id)");
}

qint64 Database::createConversation(const QString &title)
{
    QSqlQuery q(m_db);
    q.prepare("INSERT INTO conversations (title) VALUES (?)");
    q.addBindValue(title.isEmpty() ? "新对话" : title);
    if (!q.exec()) {
        qWarning() << "createConversation failed:" << q.lastError().text();
        return -1;
    }
    return q.lastInsertId().toLongLong();
}

QList<QPair<qint64, QString>> Database::conversations() const
{
    QList<QPair<qint64, QString>> list;
    QSqlQuery q("SELECT id, title FROM conversations ORDER BY updated_at DESC", m_db);
    while (q.next())
        list.append({q.value(0).toLongLong(), q.value(1).toString()});
    return list;
}

void Database::deleteConversation(qint64 id)
{
    QSqlQuery q(m_db);
    q.prepare("DELETE FROM messages WHERE conversation_id = ?");
    q.addBindValue(id);
    q.exec();

    q.prepare("DELETE FROM conversations WHERE id = ?");
    q.addBindValue(id);
    q.exec();
}

QString Database::conversationTitle(qint64 id) const
{
    QSqlQuery q(m_db);
    q.prepare("SELECT title FROM conversations WHERE id = ?");
    q.addBindValue(id);
    if (q.exec() && q.next())
        return q.value(0).toString();
    return {};
}

void Database::renameConversation(qint64 id, const QString &title)
{
    QSqlQuery q(m_db);
    q.prepare("UPDATE conversations SET title = ?, updated_at = CURRENT_TIMESTAMP WHERE id = ?");
    q.addBindValue(title);
    q.addBindValue(id);
    q.exec();
}

void Database::touchConversation(qint64 id)
{
    QSqlQuery q(m_db);
    q.prepare("UPDATE conversations SET updated_at = CURRENT_TIMESTAMP WHERE id = ?");
    q.addBindValue(id);
    q.exec();
}

qint64 Database::addMessage(qint64 convId, ChatMessage::Role role, const QString &content)
{
    QSqlQuery q(m_db);
    q.prepare("INSERT INTO messages (conversation_id, role, content) VALUES (?, ?, ?)");
    q.addBindValue(convId);
    q.addBindValue(ChatMessage::roleToString(role));
    q.addBindValue(content);
    if (!q.exec()) {
        qWarning() << "addMessage failed:" << q.lastError().text();
        return -1;
    }

    QSqlQuery q2(m_db);
    q2.prepare("UPDATE conversations SET updated_at = CURRENT_TIMESTAMP WHERE id = ?");
    q2.addBindValue(convId);
    q2.exec();

    return q.lastInsertId().toLongLong();
}

QList<ChatMessage> Database::messages(qint64 convId) const
{
    QList<ChatMessage> list;
    QSqlQuery q(m_db);
    q.prepare("SELECT id, conversation_id, role, content, created_at "
              "FROM messages WHERE conversation_id = ? ORDER BY id ASC");
    q.addBindValue(convId);
    if (!q.exec())
        return list;

    while (q.next()) {
        ChatMessage msg;
        msg.id = q.value(0).toLongLong();
        msg.conversationId = q.value(1).toLongLong();
        msg.role = ChatMessage::stringToRole(q.value(2).toString());
        msg.content = q.value(3).toString();
        msg.timestamp = QDateTime::fromString(q.value(4).toString(), Qt::ISODate);
        list.append(msg);
    }
    return list;
}

QString Database::setting(const QString &key, const QString &def) const
{
    QSqlQuery q(m_db);
    q.prepare("SELECT value FROM settings WHERE key = ?");
    q.addBindValue(key);
    if (q.exec() && q.next())
        return q.value(0).toString();
    return def;
}

void Database::setSetting(const QString &key, const QString &value)
{
    QSqlQuery q(m_db);
    q.prepare("INSERT OR REPLACE INTO settings (key, value) VALUES (?, ?)");
    q.addBindValue(key);
    q.addBindValue(value);
    q.exec();
}
