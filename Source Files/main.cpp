#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include "AuthManager.h"
#include "DataManager.h"
#include "Input.h"
#include "Logger.h"
#include "Menu.h"
#include "Report.h"
#include "User.h"

#ifdef _WIN32
#include <windows.h>
#endif

static void printWelcome() {
    std::cout << "\n";
    std::cout << "==============================================\n";
    std::cout << "          学生成绩管理系统  v2.0\n";
    std::cout << "    学生 / 教师（班主任） / 超级管理员\n";
    std::cout << "==============================================\n";
    std::cout << "提示：输入账号 0 可退出系统；默认密码见 README。\n\n";
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);   // 控制台按 UTF-8 输出，避免中文乱码
    SetConsoleCP(CP_UTF8);        // 控制台输入也按 UTF-8，避免手输中文变 GBK
#endif

    Logger::init("logs.txt");
    Report::ensureExportDir();

    App app;
    app.users = DataManager::loadUsers(app.userFile);
    app.scores = DataManager::loadScores(app.scoreFile);

    if (app.users.empty()) {
        std::cout << "错误：没有读到 users.txt,请把工作目录切换到项目根目录后重新运行。\n";
        std::cout << "例如:cd C:\\Users\\yansh\\Documents\\GitHub\\C-12-  然后  .\\a.exe\n";
        return 1;
    }
    
    std::cout << "系统启动成功，共加载 " << app.users.size() << " 个账号，"
              << app.scores.size() << " 条成绩。\n";

    while (true) {
        printWelcome();

        std::string inputUser, inputPwd;
        if (!Input::readLine("账号(0 退出）: ", inputUser)) break;
        if (inputUser.empty()) continue;
        if (inputUser == "0") break;

        if (!Input::readLine("密码: ", inputPwd)) break;

        User* me = AuthManager::login(app.users, inputUser, inputPwd);
        if (me == nullptr) {
            Logger::write(inputUser, "-", Role::Student, "登录", "失败");
            std::cout << "账号或密码错误（或账号已被禁用），请重试。\n";
            continue;
        }

        std::cout << "\n登录成功!欢迎 " << me->getName() << "(" << roleToString(me->getRole())
                  << ")\n";
        Logger::write(me->getUsername(), me->getName(), me->getRole(), "登录", "成功");

        switch (me->getRole()) {
            case Role::Student: runStudentMenu(app, me); break;
            case Role::Teacher: runTeacherMenu(app, me); break;
            case Role::Admin:   runAdminMenu(app, me); break;
        }

        Logger::write(me->getUsername(), me->getName(), me->getRole(), "退出登录", "");
        std::cout << "\n已退出登录。\n";
    }

    std::cout << "感谢使用，再见！\n";
    return 0;
}
