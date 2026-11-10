#pragma once
#include <memory>
#include <string>
#include <vector>
#include "Score.h"
#include "User.h"

// 全局应用状态：用户表 + 成绩表 + 数据文件名
struct App {
    std::vector<std::unique_ptr<User>> users;
    std::vector<Score> scores;
    std::string userFile = "users.txt";
    std::string scoreFile = "scores.txt";

    bool saveUsers();
    bool saveScores();

    User* findUser(const std::string& username);
    Student* findStudent(const std::string& username);
};

void runStudentMenu(App& app, User* me);
void runTeacherMenu(App& app, User* me);
void runAdminMenu(App& app, User* me);
