#pragma once

#include <QString>
#include <QDateTime>
#include <QStringList>

struct ChatMessage
{
    enum Role { User, Assistant, System, Tool };

    qint64 id = 0;
    qint64 conversationId = 0;
    Role role = User;
    QString content;
    QDateTime timestamp;
    QStringList imagePaths;

    static QString roleToString(Role r)
    {
        switch (r) {
        case User:      return "user";
        case Assistant: return "assistant";
        case System:    return "system";
        case Tool:      return "tool";
        }
        return "user";
    }

    static Role stringToRole(const QString &s)
    {
        if (s == "assistant") return Assistant;
        if (s == "system")    return System;
        if (s == "tool")      return Tool;
        return User;
    }
};
