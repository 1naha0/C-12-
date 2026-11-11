#pragma once
#include <memory>
#include <string>
#include <vector>

#include <QString>

#include "DataManager.h"
#include "Score.h"
#include "User.h"

// 复用控制台版的数据层：users.txt / scores.txt 格式完全一致
struct DataStore {
    std::vector<std::unique_ptr<User>> users;
    std::vector<Score> scores;

    void load() {
        users = DataManager::loadUsers("users.txt");
        scores = DataManager::loadScores("scores.txt");
    }
    void saveUsers() { DataManager::saveUsers("users.txt", users); }
    void saveScores() { DataManager::saveScores("scores.txt", scores); }

    User* findUser(const QString& id) {
        for (auto& u : users)
            if (QString::fromStdString(u->getUsername()) == id) return u.get();
        return nullptr;
    }
    Student* findStudent(const QString& id) {
        for (auto& u : users) {
            if (QString::fromStdString(u->getUsername()) != id) continue;
            return dynamic_cast<Student*>(u.get());
        }
        return nullptr;
    }
    QString nameOf(const QString& id) {
        User* u = findUser(id);
        return u ? QString::fromStdString(u->getName()) : QString();
    }
    QString classOf(const QString& id) {
        User* u = findUser(id);
        return u ? QString::fromStdString(u->getClassId()) : QString();
    }

    // 某个班的学生学号（按学号排序）
    QStringList studentsOfClass(const QString& cls) {
        QStringList ids;
        for (auto& u : users) {
            if (u->getRole() != Role::Student) continue;
            if (!cls.isEmpty() && QString::fromStdString(u->getClassId()) != cls) continue;
            ids << QString::fromStdString(u->getUsername());
        }
        ids.sort();
        return ids;
    }

    // 本班出现过的科目
    QStringList subjectsOf(const QStringList& ids) {
        QStringList subs;
        for (const auto& s : scores) {
            QString sid = QString::fromStdString(s.studentId);
            if (!ids.contains(sid)) continue;
            QString sub = QString::fromStdString(s.subject);
            if (!subs.contains(sub)) subs << sub;
        }
        subs.sort();
        return subs;
    }

    double scoreOf(const QString& id, const QString& subject, bool* found = nullptr) {
        for (const auto& s : scores) {
            if (QString::fromStdString(s.studentId) == id &&
                QString::fromStdString(s.subject) == subject) {
                if (found) *found = true;
                return s.value;
            }
        }
        if (found) *found = false;
        return 0.0;
    }

    double totalOf(const QString& id) {
        double t = 0;
        for (const auto& s : scores)
            if (QString::fromStdString(s.studentId) == id) t += s.value;
        return t;
    }
    double averageOf(const QString& id) {
        double t = 0; int n = 0;
        for (const auto& s : scores)
            if (QString::fromStdString(s.studentId) == id) { t += s.value; n++; }
        return n ? t / n : 0.0;
    }
    double gpaOf(const QString& id) {
        double t = 0; int n = 0;
        for (const auto& s : scores) {
            if (QString::fromStdString(s.studentId) != id) continue;
            t += (s.value >= 60) ? (s.value - 50) / 10.0 : 0.0;
            n++;
        }
        return n ? t / n : 0.0;
    }

    void removeScoresOf(const QString& id) {
        std::string sid = id.toStdString();
        scores.erase(std::remove_if(scores.begin(), scores.end(),
                                    [&](const Score& s) { return s.studentId == sid; }),
                     scores.end());
    }
};
