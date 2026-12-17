// Menu.cpp —— 三个角色的全部菜单逻辑（学生 5 项 / 教师 6 项 / 管理员 5 项）

#include "Menu.h"

#include "AuthManager.h"
#include "DataManager.h"
#include "FileUtil.h"
#include "Input.h"
#include "Logger.h"
#include "Report.h"
#include "ScoreService.h"
#include "TextTable.h"

#include <algorithm>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>

// ==================== App ====================
// ============ App 的两个落盘接口 ============
// 菜单里改完内存数据后调用，把用户表/成绩表整体刷回文件
bool App::saveUsers() { DataManager::saveUsers(userFile, users); return true; }
bool App::saveScores() { DataManager::saveScores(scoreFile, scores); return true; }

User* App::findUser(const std::string& username) {
    for (auto& u : users)
        if (u->getUsername() == username) return u.get();
    return nullptr;
}

Student* App::findStudent(const std::string& username) {
    for (auto& u : users) {
        if (u->getUsername() != username) continue;
        return dynamic_cast<Student*>(u.get());
    }
    return nullptr;
}

// ---------------- 内部工具 ----------------
// 读菜单编号；失败（EOF）返回 false
bool askInt(const std::string& prompt, int lo, int hi, int& out) {
    while (true) {
        if (!Input::readInt(prompt, out)) return false;
        if (out >= lo && out <= hi) return true;
        std::cout << "输入无效，请输入 " << lo << "~" << hi << " 之间的数字。\n";
    }
}

// 打印分割线
void line(int n = 74, char c = '-') { std::cout << std::string(n, c) << "\n"; }

// 保留一位小数的字符串（表格里用）
std::string f1(double v) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(1) << v;
    return oss.str();
}

// 取某个班的学生学号列表（cls 为空时表示全部），多个菜单复用
std::vector<std::string> classIds(App& app, const std::string& classId) {
    return Report::studentIdsOfClass(app.users, classId);
}

// 学号 -> 姓名（找不到返回“-”）
std::string nameOf(App& app, const std::string& id) {
    User* u = app.findUser(id);
    return u ? u->getName() : "?";
}

// 学号 -> 班级
std::string classOf(App& app, const std::string& id) {
    User* u = app.findUser(id);
    return u ? u->getClassId() : "";
}

// ---------------- 通用：改密码 ----------------
// 改密码：三个角色共用，改完落盘 + 记日志
void changePassword(App& app, User* me) {
    std::string oldP, newP, again;
    if (!Input::readLine("原密码: ", oldP)) return;
    if (oldP != me->getPassword()) {
        std::cout << "原密码错误！\n";
        Logger::write(me->getUsername(), me->getName(), me->getRole(), "修改密码", "失败：原密码错误");
        return;
    }
    if (!Input::readLine("新密码（至少 4 位）: ", newP)) return;
    if (newP.size() < 4) { std::cout << "新密码太短，修改失败。\n"; return; }
    if (!Input::readLine("再次输入新密码: ", again)) return;
    if (newP != again) { std::cout << "两次输入不一致，修改失败。\n"; return; }

    me->setPassword(newP);
    app.saveUsers();
    Logger::write(me->getUsername(), me->getName(), me->getRole(), "修改密码", "成功");
    std::cout << "密码修改成功！\n";
}

// 打印一组日志（表格形式），管理员菜单和“我的登录记录”都用它
void printLogs(const std::vector<LogEntry>& logs) {
    if (logs.empty()) { std::cout << "暂无记录。\n"; return; }
    std::cout << TT::pad("时间", 20) << TT::pad("账号", 10) << TT::pad("操作", 16) << "详情\n";
    line();
    size_t start = logs.size() > 15 ? logs.size() - 15 : 0;
    for (size_t i = start; i < logs.size(); ++i) {
        std::cout << TT::pad(logs[i].time, 20) << TT::pad(logs[i].account, 10)
                  << TT::pad(logs[i].action, 16) << logs[i].detail << "\n";
    }
    if (logs.size() > 15) std::cout << "（仅显示最近 15 条，共 " << logs.size() << " 条）\n";
}

// “账号管理”子菜单：改密码 / 看登录记录
void accountMenu(App& app, User* me) {
    while (true) {
        std::cout << "\n--- 账号管理 ---\n1. 修改密码\n2. 查看登录记录\n0. 返回\n";
        int c = 0;
        if (!askInt("请选择: ", 0, 2, c)) return;
        if (c == 0) return;
        if (c == 1) changePassword(app, me);
        else {
            auto logs = Logger::query(me->getUsername(), "登录");
            std::cout << "\n===== 我的登录记录 =====\n";
            printLogs(logs);
        }
    }
}

// ---------------- 通用：成绩单 ----------------
// 打印某个学生的各科成绩 + 总分平均分
void printMyScores(App& app, const std::string& id) {
    double total = 0;
    int n = 0;
    std::cout << TT::pad("科目", 12) << TT::pad("成绩", 8) << "学期\n";
    line(40);
    for (const auto& s : app.scores) {
        if (s.studentId != id) continue;
        std::cout << TT::pad(s.subject, 12) << TT::padL(f1(s.value), 8) << s.term << "\n";
        total += s.value;
        n++;
    }
    if (n == 0) { std::cout << "暂无成绩记录。\n"; return; }
    line(40);
    std::cout << "总分: " << f1(total) << "    平均分: " << f1(total / n) << "    科目数: " << n
              << "\n";
}

// ==================== 学生菜单 ====================
// 学生功能的各个入口
void studentAccount(App& app, User* me) { accountMenu(app, me); }

// 个人信息：学号/姓名/性别/年级/班级/电话
void studentInfo(App& app, User* me) {
    Student* stu = dynamic_cast<Student*>(me);
    std::cout << "\n===== 个人信息 =====\n";
    std::cout << "学号: " << me->getUsername() << "\n";
    std::cout << "姓名: " << me->getName() << "\n"; accountMenu(app, me);
    std::cout << "角色: " << roleToString(me->getRole()) << "\n";
    std::cout << "账号状态: " << (me->isEnabled() ? "正常" : "已禁用") << "\n";
    if (stu) {
        std::cout << "性别: " << stu->getGender() << "\n";
        std::cout << "年级: " << stu->getGrade() << "\n";
        std::cout << "班级: " << stu->getClassId() << "\n";
        std::cout << "电话: " << stu->getPhone() << "\n";
    }
    line();
}

// 成绩查询：调用 printMyScores
void studentScores(App& app, User* me) {
    std::cout << "\n===== 成绩信息 =====\n";
    printMyScores(app, me->getUsername());
    Logger::write(me->getUsername(), me->getName(), me->getRole(), "查询成绩", "本人成绩");
}

// 学业统计：平均绩点、班级总分排名、平均分排名、单科排名
void studentStatistics(App& app, User* me) {
    const std::string id = me->getUsername();
    const std::string cls = me->getClassId();
    auto ids = classIds(app, cls);
    if (ids.empty()) { std::cout << "本班暂无数据。\n"; return; }

    std::cout << "\n===== 学业数据统计 =====\n";
    std::cout << "班级: " << cls << "    班级人数: " << ids.size() << "\n";
    std::cout << "平均绩点: " << std::fixed << std::setprecision(2) << Report::gpaOf(app.scores, id)
              << "    总分: " << std::setprecision(1) << Report::totalOf(app.scores, id)
              << "    平均分: " << Report::averageOf(app.scores, id) << "\n\n";

    // 班级总分排名
    auto totalRank = Report::rankByTotal(app.scores, ids, true);
    for (size_t i = 0; i < totalRank.size(); ++i) {
        if (totalRank[i].first == id) {
            std::cout << "班级总分排名: 第 " << (i + 1) << " 名 / " << totalRank.size() << " 人\n";
            break;
        }
    }
    // 班级平均分排名
    std::vector<std::pair<std::string, double>> avgRank;
    for (const auto& sid : ids) avgRank.push_back({sid, Report::averageOf(app.scores, sid)});
    std::sort(avgRank.begin(), avgRank.end(),
              [](const auto& a, const auto& b) { return a.second > b.second; });
    for (size_t i = 0; i < avgRank.size(); ++i) {
        if (avgRank[i].first == id) {
            std::cout << "班级平均分排名: 第 " << (i + 1) << " 名 / " << avgRank.size() << " 人\n";
            break;
        }
    }

    // 单科排名
    auto subs = Report::subjectList(app.scores, ids);
    std::cout << "\n单科排名:\n";
    for (const auto& sub : subs) {
        auto r = Report::rankBySubject(app.scores, ids, sub, true);
        for (size_t i = 0; i < r.size(); ++i) {
            if (r[i].first == id) {
                std::cout << "  " << std::left << std::setw(8) << sub << " 第 " << (i + 1)
                          << " 名 / " << r.size() << " 人   成绩 " << std::fixed
                          << std::setprecision(1) << r[i].second << "\n";
                break;
            }
        }
    }
    Logger::write(me->getUsername(), me->getName(), me->getRole(), "查看统计", "绩点与排名");
}

// 数据导出：把成绩单写成 txt 存到 exports/，并记日志
void studentExport(App& app, User* me) {
    std::cout << "\n导出范围:1. 全部成绩   2. 单科成绩\n";
    int c = 0;
    if (!askInt("请选择: ", 1, 2, c)) return;
    std::string subject;
    if (c == 2) {
        subject = Input::askLine("请输入科目名: ");
        if (subject.empty()) return;
    }
    Report::ensureExportDir();
    std::string path = Report::exportPath(me->getUsername() + "_成绩单");

    std::vector<std::string> lines;
    lines.push_back("========== 个人成绩报表 ==========");
    lines.push_back("学号: " + me->getUsername() + "  姓名: " + me->getName() +
                    "  班级: " + me->getClassId());
    lines.push_back("导出时间: " + Logger::now());
    lines.push_back(std::string(60, '-'));
    lines.push_back("科目\t成绩\t学期");

    double total = 0;
    int n = 0;
    for (const auto& s : app.scores) {
        if (s.studentId != me->getUsername()) continue;
        if (c == 2 && s.subject != subject) continue;
        std::ostringstream oss;
        oss << s.subject << "\t" << std::fixed << std::setprecision(1) << s.value << "\t" << s.term;
        lines.push_back(oss.str());
        total += s.value;
        n++;
    }
    if (n == 0) { std::cout << "没有符合条件的成绩。\n"; return; }
    lines.push_back(std::string(60, '-'));
    {
        std::ostringstream oss;
        oss << "总分: " << std::fixed << std::setprecision(1) << total << "  平均分: " << total / n;
        lines.push_back(oss.str());
    }

    if (Report::saveLines(path, lines)) {
        std::cout << "导出成功: " << path << "\n";
        Logger::write(me->getUsername(), me->getName(), me->getRole(), "导出数据", path);
    } else {
        std::cout << "导出失败，请检查目录权限。\n";
    }
}

// 学生主菜单：循环显示选项，选 0 返回登录界面
void runStudentMenu(App& app, User* me) {
    while (true) {
        me->showMenu();
        int c = -1;
        if (!askInt("请选择操作: ", 0, 5, c)) return;
        if (c == 0) return;
        switch (c) {
            case 1: studentAccount(app, me); break;
            case 2: studentInfo(app, me); break;
            case 3: studentScores(app, me); break;
            case 4: studentStatistics(app, me); break;
            case 5: studentExport(app, me); break;
        }
    }
}

// ==================== 教师菜单 ====================
// 教师功能入口从这里开始；本函数：本班学生名单（表格）
void teacherStudentList(App& app, const std::string& cls) {
    auto ids = classIds(app, cls);
    std::cout << "\n===== " << cls << " 学生名单（" << ids.size() << " 人）=====\n";
    std::cout << TT::pad("学号", 12) << TT::pad("姓名", 10) << TT::pad("性别", 6)
              << TT::pad("年级", 10) << TT::pad("班级", 12) << "电话\n";
    line(74);
    for (const auto& id : ids) {
        Student* s = app.findStudent(id);
        if (!s) continue;
        std::cout << TT::pad(s->getUsername(), 12) << TT::pad(s->getName(), 10)
                  << TT::pad(s->getGender(), 6) << TT::pad(s->getGrade(), 10)
                  << TT::pad(s->getClassId(), 12) << s->getPhone() << "\n";
    }
}

// 学号/姓名关键字模糊检索-------------------------------------
void teacherSearch(App& app, const std::string& cls) {
    std::string key = Input::askLine("请输入学号或姓名关键字: ");
    if (key.empty()) return;
    auto ids = classIds(app, cls);
    int found = 0;
    std::cout << "\n===== 检索结果 =====\n";
    for (const auto& id : ids) {
        Student* s = app.findStudent(id);
        if (!s) continue;
        if (s->getUsername().find(key) == std::string::npos &&
            s->getName().find(key) == std::string::npos) continue;
        std::cout << s->getUsername() << "  " << s->getName() << "  " << s->getGender()
                  << "  " << s->getGrade() << "  " << s->getClassId() << "  " << s->getPhone()
                  << "\n";
        found++;
    }
    if (!found) std::cout << "没有匹配的学生。\n";
}

// 编辑学生信息：每项都可以直接回车跳过（不改）
void teacherEditStudent(App& app, User* me, const std::string& cls) {
    std::string id = Input::askLine("请输入要编辑的学生学号: ");
    Student* s = app.findStudent(id);
    if (!s || s->getClassId() != cls) { std::cout << "本班没有该学生。\n"; return; }

    std::cout << "当前信息: " << s->getName() << " " << s->getGender() << " " << s->getGrade()
              << " " << s->getClassId() << " " << s->getPhone() << "\n";
    std::string v;
    if (!Input::readLine("新性别（直接回车跳过）: ", v)) return;
    if (!v.empty()) s->setGender(v);
    if (!Input::readLine("新年级（直接回车跳过）: ", v)) return;
    if (!v.empty()) s->setGrade(v);
    if (!Input::readLine("新班级（直接回车跳过）: ", v)) return;
    if (!v.empty()) s->setClassId(v);
    if (!Input::readLine("新电话（直接回车跳过）: ", v)) return;
    if (!v.empty()) s->setPhone(v);

    app.saveUsers();
    Logger::write(me->getUsername(), me->getName(), me->getRole(), "编辑学生信息", id);
    std::cout << "已保存。\n";
}

// “学生信息管理”子菜单
void studentInfoMenu(App& app, User* me, const std::string& cls) {
    while (true) {
        std::cout << "\n--- 学生信息管理 ---\n1. 查看本班名单\n2. 关键字检索\n"
                     "3. 编辑学生信息\n0. 返回\n";
        int c = 0;
        if (!askInt("请选择: ", 0, 3, c)) return;
        if (c == 0) return;
        if (c == 1) teacherStudentList(app, cls);
        else if (c == 2) teacherSearch(app, cls);
        else teacherEditStudent(app, me, cls);
    }
}

// 本班全科成绩表：行是学生、列是科目，最后两列是总分和平均。打印本班的全科成绩表
void printClassScoreTable(App& app, const std::string& cls) {
    auto ids = classIds(app, cls);
    auto subs = Report::subjectList(app.scores, ids);
    if (ids.empty()) { std::cout << "本班暂无学生。\n"; return; }
    std::cout << "\n===== " << cls << " 全科成绩 =====\n";
    std::cout << TT::pad("学号", 12) << TT::pad("姓名", 10);
    for (const auto& sub : subs) std::cout << TT::pad(sub, 8);
    std::cout << TT::pad("总分", 9) << "平均\n";
    line(22 + subs.size() * 8 + 9);
    for (const auto& id : ids) {
        std::cout << TT::pad(id, 12) << TT::pad(nameOf(app, id), 10);
        for (const auto& sub : subs) {
            double v = -1;
            for (const auto& s : app.scores)
                if (s.studentId == id && s.subject == sub) { v = s.value; break; }
            if (v < 0) std::cout << TT::pad("-", 8);
            else std::cout << TT::padL(f1(v), 8);
        }
        std::cout << TT::padL(f1(Report::totalOf(app.scores, id)), 9)
                  << TT::padL(f1(Report::averageOf(app.scores, id)), 8) << "\n";
    }
}

// 录入/修改成绩：0~100 校验，走 ScoreService 的接口
void teacherScoreEdit(App& app, User* me, const std::string& cls) {
    std::string id = Input::askLine("学号: ");
    Student* s = app.findStudent(id);
    if (!s || s->getClassId() != cls) { std::cout << "本班没有该学生。\n"; return; }

    std::string subject = Input::askLine("科目: ");
    if (subject.empty()) return;
    double sc = 0;
    while (true) {
        if (!Input::readDouble("成绩(0-100): ", sc)) return;
        if (sc >= 0 && sc <= 100) break;
        std::cout << "成绩必须在 0~100 之间，请重新输入。\n";
    }

    bool updated = ScoreService::updateScore(app.scores, id, subject, sc);
    if (!updated) {
        std::string term = Input::askLine("该科目还没有成绩，请输入学期(如 2025-2026-1): ");
        if (term.empty()) term = "2025-2026-1";
        ScoreService::updateScore(app.scores, id, subject, sc, term, true);
        std::cout << "已新增成绩。\n";
    } else {
        std::cout << "已修改成绩。\n";
    }
    app.saveScores();
    Logger::write(me->getUsername(), me->getName(), me->getRole(), "录入成绩",
                  id + " " + subject + "=" + std::to_string(static_cast<int>(sc)));
}

// 批量导入：读 import_scores.txt（# 开头为注释），逐行校验后写入
void teacherBatchImport(App& app, User* me, const std::string& cls) {
    std::string path = Input::askLine("导入文件路径（如 import_scores.txt): ");
    std::ifstream in;
    if (!FileUtil::openIn(path, in)) { std::cout << "打不开文件: " << path << "\n"; return; }

    int ok = 0, bad = 0;
    std::string lineText;
    while (std::getline(in, lineText)) {
        if (lineText.empty() || lineText[0] == '#') continue;
        std::stringstream ss(lineText);
        std::string id, subject, scoreStr, term = "2025-2026-1";
        if (!std::getline(ss, id, ',')) { bad++; continue; }
        if (!std::getline(ss, subject, ',')) { bad++; continue; }
        if (!std::getline(ss, scoreStr, ',')) { bad++; continue; }
        if (!std::getline(ss, term, ',')) term = "2025-2026-1";

        double v = 0;
        try { v = std::stod(scoreStr); } catch (...) { bad++; continue; }
        Student* s = app.findStudent(id);
        if (!s || s->getClassId() != cls || v < 0 || v > 100) { bad++; continue; }

        if (!ScoreService::updateScore(app.scores, id, subject, v))
            ScoreService::updateScore(app.scores, id, subject, v, term, true);
        ok++;
    }
    app.saveScores();
    Logger::write(me->getUsername(), me->getName(), me->getRole(), "批量导入成绩",
                  path + " 成功" + std::to_string(ok) + "条/失败" + std::to_string(bad) + "条");
    std::cout << "导入完成：成功 " << ok << " 条，跳过 " << bad << " 条。\n";
}

// “成绩管理”子菜单
void teacherScoreMenu(App& app, User* me, const std::string& cls) {
    while (true) {
        std::cout << "\n--- 成绩管理 ---\n1. 查看本班成绩\n2. 录入/修改成绩\n"
                     "3. 批量导入(TXT)\n0. 返回\n";
        int c = 0;
        if (!askInt("请选择: ", 0, 3, c)) return;
        if (c == 0) return;
        if (c == 1) printClassScoreTable(app, cls);
        else if (c == 2) teacherScoreEdit(app, me, cls);
        else teacherBatchImport(app, me, cls);
    }
}

// 排名：总分/单科，可切换升序降序
void teacherRank(App& app, const std::string& cls) {
    auto ids = classIds(app, cls);
    if (ids.empty()) { std::cout << "本班暂无学生。\n"; return; }

    std::cout << "\n1. 总分排名   2. 单科排名\n";
    int c = 0;
    if (!askInt("请选择: ", 1, 2, c)) return;

    std::string subject;
    if (c == 2) {
        auto subs = Report::subjectList(app.scores, ids);
        std::cout << "可选科目: ";
        for (const auto& s : subs) std::cout << s << " ";
        std::cout << "\n";
        subject = Input::askLine("科目: ");
        if (subject.empty()) return;
    }
    int order = 0;
    std::cout << "1. 降序（高→低）  2. 升序（低→高）\n";
    if (!askInt("请选择: ", 1, 2, order)) return;
    bool desc = (order == 1);

    auto rank = (c == 1) ? Report::rankByTotal(app.scores, ids, desc)
                         : Report::rankBySubject(app.scores, ids, subject, desc);
    std::cout << "\n===== " << (c == 1 ? "总分" : subject) << " 排名（"
              << (desc ? "降序" : "升序") << "）=====\n";
    std::cout << TT::pad("名次", 6) << TT::pad("学号", 12) << TT::pad("姓名", 10) << "成绩\n";
    line(40);
    for (size_t i = 0; i < rank.size(); ++i) {
        std::cout << TT::pad(std::to_string(i + 1), 6) << TT::pad(rank[i].first, 12)
                  << TT::pad(nameOf(app, rank[i].first), 10) << f1(rank[i].second) << "\n";
    }
}

// 班级统计：各科平均/最高/最低/及格率 + 柱状图 + 饼图
void teacherStats(App& app, const std::string& cls) {
    auto ids = classIds(app, cls);
    if (ids.empty()) { std::cout << "本班暂无学生。\n"; return; }
    auto stats = Report::classStats(app.scores, ids);
    std::cout << "\n===== " << cls << " 班级统计 =====\n";
    Report::printClassStats(stats);

    std::vector<std::string> labels;
    std::vector<double> avgs;
    for (const auto& s : stats) { labels.push_back(s.subject); avgs.push_back(s.avg); }
    Report::barChart("各科平均分", labels, avgs);

    if (!stats.empty()) {
        // 及格 / 不及格只分两块，饼图才看得清
        int passAll = 0, failAll = 0;
        for (const auto& s : stats) { passAll += s.pass; failAll += s.fail; }
        Report::pieChart("全班及格情况（人次）", {"及格", "不及格"},
                         {static_cast<double>(passAll), static_cast<double>(failAll)});
    }
    Report::scoreDistribution(app.scores, ids);
    Logger::write("system", "教师", Role::Teacher, "查看班级统计", cls);
}

// 教师导出：名单、成绩单、排名表、统计报表
void teacherExport(App& app, User* me, const std::string& cls) {
    std::cout << "\n1. 班级学生名单\n2. 全科成绩单\n3. 排名表\n4. 统计报表\n0. 返回\n";
    int c = 0;
    if (!askInt("请选择: ", 0, 4, c)) return;
    if (c == 0) return;

    Report::ensureExportDir();
    std::vector<std::string> lines;
    std::string tag;
    auto ids = classIds(app, cls);

    if (c == 1) {
        tag = "学生名单";
        lines.push_back("班级: " + cls + "  人数: " + std::to_string(ids.size()));
        lines.push_back("学号\t姓名\t性别\t年级\t班级\t电话");
        for (const auto& id : ids) {
            Student* s = app.findStudent(id);
            if (!s) continue;
            lines.push_back(s->getUsername() + "\t" + s->getName() + "\t" + s->getGender() + "\t" +
                            s->getGrade() + "\t" + s->getClassId() + "\t" + s->getPhone());
        }
    } else if (c == 2) {
        tag = "全科成绩单";
        auto subs = Report::subjectList(app.scores, ids);
        std::string head = "学号\t姓名";
        for (const auto& s : subs) head += "\t" + s;
        head += "\t总分\t平均分";
        lines.push_back(head);
        for (const auto& id : ids) {
            std::ostringstream oss;
            oss << id << "\t" << nameOf(app, id);
            for (const auto& sub : subs) {
                double v = -1;
                for (const auto& s : app.scores)
                    if (s.studentId == id && s.subject == sub) { v = s.value; break; }
                oss << "\t";
                if (v >= 0) oss << std::fixed << std::setprecision(1) << v; else oss << "-";
            }
            oss << "\t" << std::fixed << std::setprecision(1) << Report::totalOf(app.scores, id)
                << "\t" << Report::averageOf(app.scores, id);
            lines.push_back(oss.str());
        }
    } else if (c == 3) {
        tag = "排名表";
        auto rank = Report::rankByTotal(app.scores, ids, true);
        lines.push_back("名次\t学号\t姓名\t总分\t平均分");
        for (size_t i = 0; i < rank.size(); ++i) {
            std::ostringstream oss;
            oss << (i + 1) << "\t" << rank[i].first << "\t" << nameOf(app, rank[i].first) << "\t"
                << std::fixed << std::setprecision(1) << rank[i].second << "\t"
                << Report::averageOf(app.scores, rank[i].first);
            lines.push_back(oss.str());
        }
    } else {
        tag = "统计报表";
        auto stats = Report::classStats(app.scores, ids);
        lines.push_back("班级: " + cls);
        lines.push_back("科目\t人数\t平均分\t最高分\t最低分\t及格\t不及格\t及格率");
        for (const auto& s : stats) {
            std::ostringstream oss;
            oss << s.subject << "\t" << s.count << "\t" << std::fixed << std::setprecision(1)
                << s.avg << "\t" << s.maxScore << "\t" << s.minScore << "\t" << s.pass << "\t"
                << s.fail << "\t" << s.passRate << "%";
            lines.push_back(oss.str());
        }
    }

    std::string path = Report::exportPath(cls + "_" + tag);
    if (Report::saveLines(path, lines)) {
        std::cout << "导出成功: " << path << "\n";
        Logger::write(me->getUsername(), me->getName(), me->getRole(), "导出数据", path);
    } else {
        std::cout << "导出失败。\n";
    }
}

// 教师主菜单（带所辖班级提示）
void runTeacherMenu(App& app, User* me) {
    const std::string cls = me->getClassId();
    if (cls.empty()) {
        std::cout << "当前教师账号未分配班级，请联系管理员设置。\n";
        return;
    }
    while (true) {
        me->showMenu();
        int c = -1;
        if (!askInt("请选择操作: ", 0, 6, c)) return;
        if (c == 0) return;
        switch (c) {
            case 1: accountMenu(app, me); break;
            case 2: studentInfoMenu(app, me, cls); break;
            case 3: teacherScoreMenu(app, me, cls); break;
            case 4: teacherRank(app, cls); break;
            case 5: teacherStats(app, cls); break;
            case 6: teacherExport(app, me, cls); break;
        }
    }
}

// ==================== 管理员菜单 ====================
// 管理员功能入口从这里开始；本函数：查看全部账号
void adminListUsers(App& app) {
    std::cout << "\n===== 全部账号 =====\n";
    std::cout << TT::pad("账号", 12) << TT::pad("姓名", 12) << TT::pad("角色", 10)
              << TT::pad("状态", 6) << "班级\n";
    line(60);
    for (const auto& u : app.users) {
        std::cout << TT::pad(u->getUsername(), 12) << TT::pad(u->getName(), 12)
                  << TT::pad(roleToString(u->getRole()), 10)
                  << TT::pad(u->isEnabled() ? "正常" : "禁用", 6) << u->getClassId() << "\n";
    }
}

// 新增单个账号（按角色输入不同字段）
void adminAddUser(App& app, User* me) {
    std::string username = Input::askLine("账号: ");
    if (username.empty()) return;
    if (app.findUser(username)) { std::cout << "该账号已存在！\n"; return; }
    std::string password = Input::askLine("初始密码: ");
    std::string name = Input::askLine("姓名: ");
    std::cout << "角色: 1. 学生  2. 教师  3. 管理员\n";
    int r = 0;
    if (!askInt("请选择: ", 1, 3, r)) return;

    if (r == 1) {
        std::string gender = Input::askLine("性别: ");
        std::string grade = Input::askLine("年级: ");
        std::string cls = Input::askLine("班级: ");
        std::string phone = Input::askLine("电话: ");
        app.users.push_back(std::make_unique<Student>(username, password, name, true, gender, grade,
                                                      cls, phone));
    } else if (r == 2) {
        std::string cls = Input::askLine("所辖班级: ");
        app.users.push_back(std::make_unique<Teacher>(username, password, name, true, cls));
    } else {
        app.users.push_back(std::make_unique<Admin>(username, password, name, true));
    }
    app.saveUsers();
    Logger::write(me->getUsername(), me->getName(), me->getRole(), "新增账号", username);
    std::cout << "创建成功。\n";
}

// 批量新增：读 import_users.txt
void adminBatchAdd(App& app, User* me) {
    std::string path = Input::askLine("账号文件路径（如 import_users.txt）: ");
    std::ifstream in;
    if (!FileUtil::openIn(path, in)) { std::cout << "打不开文件: " << path << "\n"; return; }

    int ok = 0, bad = 0;
    std::string lineText;
    while (std::getline(in, lineText)) {
        if (lineText.empty() || lineText[0] == '#') continue;
        std::stringstream ss(lineText);
        std::string username, password, name, roleStr, enabledStr;
        if (!std::getline(ss, username, ',') || !std::getline(ss, password, ',') ||
            !std::getline(ss, name, ',') || !std::getline(ss, roleStr, ',') ||
            !std::getline(ss, enabledStr, ',')) { bad++; continue; }
        if (app.findUser(username)) { bad++; continue; }

        if (roleStr == "student") {
            std::string gender, grade, cls, phone;
            std::getline(ss, gender, ',');
            std::getline(ss, grade, ',');
            std::getline(ss, cls, ',');
            std::getline(ss, phone, ',');
            app.users.push_back(std::make_unique<Student>(username, password, name, true, gender,
                                                          grade, cls, phone));
            ok++;
        } else if (roleStr == "teacher") {
            std::string cls;
            std::getline(ss, cls, ',');
            app.users.push_back(std::make_unique<Teacher>(username, password, name, true, cls));
            ok++;
        } else if (roleStr == "admin") {
            app.users.push_back(std::make_unique<Admin>(username, password, name, true));
            ok++;
        } else {
            bad++;
        }
    }
    app.saveUsers();
    Logger::write(me->getUsername(), me->getName(), me->getRole(), "批量新增账号",
                  path + " 成功" + std::to_string(ok) + "/跳过" + std::to_string(bad));
    std::cout << "完成：新增 " << ok << " 个，跳过 " << bad << " 个。\n";
}

// 删除账号：连带删除这个人的成绩
void adminDeleteUser(App& app, User* me) {
    std::string username = Input::askLine("要删除的账号: ");
    if (username == me->getUsername()) { std::cout << "不能删除当前登录的账号！\n"; return; }
    auto it = std::find_if(app.users.begin(), app.users.end(),
                           [&](const auto& u) { return u->getUsername() == username; });
    if (it == app.users.end()) { std::cout << "找不到该账号。\n"; return; }
    if (!Input::confirm("确认删除 " + username + " 及其成绩吗？")) return;

    app.scores.erase(std::remove_if(app.scores.begin(), app.scores.end(),
                                    [&](const Score& s) { return s.studentId == username; }),
                     app.scores.end());
    app.users.erase(it);
    app.saveUsers();
    app.saveScores();
    Logger::write(me->getUsername(), me->getName(), me->getRole(), "删除账号", username);
    std::cout << "已删除。\n";
}

// 启用/禁用账号（禁用后登录会被拒绝）
void adminToggleUser(App& app, User* me) {
    std::string username = Input::askLine("账号: ");
    User* u = app.findUser(username);
    if (!u) { std::cout << "找不到该账号。\n"; return; }
    if (u == me) { std::cout << "不能禁用自己。\n"; return; }
    u->setEnabled(!u->isEnabled());
    app.saveUsers();
    Logger::write(me->getUsername(), me->getName(), me->getRole(), "启用/禁用账号",
                  username + (u->isEnabled() ? " -> 启用" : " -> 禁用"));
    std::cout << "当前状态: " << (u->isEnabled() ? "启用" : "禁用") << "\n";
}

// 重置密码为默认值
void adminResetPwd(App& app, User* me) {
    std::string username = Input::askLine("账号: ");
    User* u = app.findUser(username);
    if (!u) { std::cout << "找不到该账号。\n"; return; }
    std::string pwd = Input::askLine("新密码（直接回车用 123456）: ");
    if (pwd.empty()) pwd = "123456";
    u->setPassword(pwd);
    app.saveUsers();
    Logger::write(me->getUsername(), me->getName(), me->getRole(), "重置密码",
                  username + " -> " + pwd);
    std::cout << "已重置。\n";
}

// “全局账号管理”子菜单
void adminAccounts(App& app, User* me) {
    while (true) {
        std::cout << "\n--- 全局账号管理 ---\n1. 查看全部账号\n2. 新增账号\n3. 批量新增(TXT)\n"
                     "4. 删除账号\n5. 启用/禁用\n6. 重置密码\n0. 返回\n";
        int c = 0;
        if (!askInt("请选择: ", 0, 6, c)) return;
        if (c == 0) return;
        switch (c) {
            case 1: adminListUsers(app); break;
            case 2: adminAddUser(app, me); break;
            case 3: adminBatchAdd(app, me); break;
            case 4: adminDeleteUser(app, me); break;
            case 5: adminToggleUser(app, me); break;
            case 6: adminResetPwd(app, me); break;
        }
    }
}

// 清理无效成绩：学号不存在、分数越界的记录
void adminCleanScores(App& app, User* me) {
    size_t before = app.scores.size();
    app.scores.erase(std::remove_if(app.scores.begin(), app.scores.end(),
                                    [&](const Score& s) { return app.findStudent(s.studentId) == nullptr; }),
                     app.scores.end());
    size_t removed = before - app.scores.size();
    app.saveScores();
    Logger::write(me->getUsername(), me->getName(), me->getRole(), "清理无效成绩",
                  std::to_string(removed) + " 条");
    std::cout << "已清理 " << removed << " 条无效成绩。\n";
}

// 成绩全量管理：增删改
void adminScores(App& app, User* me) {
    while (true) {
        std::cout << "\n--- 成绩数据管理 ---\n1. 查看全部成绩\n2. 新增/修改成绩\n"
                     "3. 删除成绩\n4. 清理无效成绩\n0. 返回\n";
        int c = 0;
        if (!askInt("请选择: ", 0, 4, c)) return;
        if (c == 0) return;
        if (c == 1) {
            std::cout << TT::pad("学号", 12) << TT::pad("姓名", 10) << TT::pad("科目", 10)
                      << TT::pad("成绩", 8) << "学期\n";
            line(60);
            for (const auto& s : app.scores)
                std::cout << TT::pad(s.studentId, 12) << TT::pad(nameOf(app, s.studentId), 10)
                          << TT::pad(s.subject, 10) << TT::padL(f1(s.value), 8) << s.term << "\n";
        } else if (c == 2) {
            std::string id = Input::askLine("学号: ");
            if (!app.findStudent(id)) { std::cout << "该学生不存在。\n"; continue; }
            std::string subject = Input::askLine("科目: ");
            double v = 0;
            if (!Input::readDouble("成绩(0-100): ", v)) return;
            if (v < 0 || v > 100) { std::cout << "成绩非法。\n"; continue; }
            if (!ScoreService::updateScore(app.scores, id, subject, v)) {
                std::string term = Input::askLine("学期: ");
                ScoreService::updateScore(app.scores, id, subject, v,
                                          term.empty() ? "2025-2026-1" : term, true);
            }
            app.saveScores();
            Logger::write(me->getUsername(), me->getName(), me->getRole(), "修改成绩",
                          id + " " + subject);
            std::cout << "已保存。\n";
        } else if (c == 3) {
            std::string id = Input::askLine("学号: ");
            std::string subject = Input::askLine("科目: ");
            size_t before = app.scores.size();
            app.scores.erase(std::remove_if(app.scores.begin(), app.scores.end(),
                                            [&](const Score& s) {
                                                return s.studentId == id && s.subject == subject;
                                            }),
                             app.scores.end());
            app.saveScores();
            std::cout << (before == app.scores.size() ? "没有找到这条记录。\n" : "已删除。\n");
            Logger::write(me->getUsername(), me->getName(), me->getRole(), "删除成绩", id + " " + subject);
        } else {
            adminCleanScores(app, me);
        }
    }
}

// 学生信息全量管理
void adminStudentData(App& app, User* me) {
    while (true) {
        std::cout << "\n--- 学生信息管理 ---\n1. 查看全部学生\n2. 新增学生\n"
                     "3. 修改学生信息\n4. 删除学生\n0. 返回\n";
        int c = 0;
        if (!askInt("请选择: ", 0, 4, c)) return;
        if (c == 0) return;
        if (c == 1) {
            for (const auto& u : app.users)
                if (u->getRole() == Role::Student)
                    std::cout << TT::pad(u->getUsername(), 12) << TT::pad(u->getName(), 10)
                              << TT::pad(u->getClassId(), 12)
                              << (u->isEnabled() ? "正常" : "禁用") << "\n";
        } else if (c == 2) {
            adminAddUser(app, me);
        } else if (c == 3) {
            std::string id = Input::askLine("学号: ");
            Student* s = app.findStudent(id);
            if (!s) { std::cout << "找不到该学生。\n"; continue; }
            std::string v;
            if (!Input::readLine("姓名（回车跳过）: ", v)) return;
            if (!v.empty()) s->setName(v);
            if (!Input::readLine("性别（回车跳过）: ", v)) return;
            if (!v.empty()) s->setGender(v);
            if (!Input::readLine("年级（回车跳过）: ", v)) return;
            if (!v.empty()) s->setGrade(v);
            if (!Input::readLine("班级（回车跳过）: ", v)) return;
            if (!v.empty()) s->setClassId(v);
            if (!Input::readLine("电话（回车跳过）: ", v)) return;
            if (!v.empty()) s->setPhone(v);
            app.saveUsers();
            Logger::write(me->getUsername(), me->getName(), me->getRole(), "修改学生信息", id);
            std::cout << "已保存。\n";
        } else {
            adminDeleteUser(app, me);
        }
    }
}

// “全量数据管理”子菜单
void adminData(App& app, User* me) {
    while (true) {
        std::cout << "\n--- 全量数据管理 ---\n1. 学生信息\n2. 成绩数据\n0. 返回\n";
        int c = 0;
        if (!askInt("请选择: ", 0, 2, c)) return;
        if (c == 0) return;
        if (c == 1) adminStudentData(app, me);
        else adminScores(app, me);
    }
}

// 操作日志：最近记录 / 按账号查 / 导出 / 清空
void adminLogs(App& app, User* me) {
    while (true) {
        std::cout << "\n--- 操作日志 ---\n1. 最近 20 条\n2. 按账号检索\n3. 导出日志\n"
                     "4. 清空日志\n0. 返回\n";
        int c = 0;
        if (!askInt("请选择: ", 0, 4, c)) return;
        if (c == 0) return;

        if (c == 1) {
            printLogs(Logger::tail(20));
        } else if (c == 2) {
            std::string acc = Input::askLine("账号（回车查全部）: ");
            printLogs(Logger::query(acc, ""));
        } else if (c == 3) {
            Report::ensureExportDir();
            std::string path = Report::exportPath("操作日志");
            if (Logger::exportTo(path, Logger::loadAll())) {
                std::cout << "已导出: " << path << "\n";
                Logger::write(me->getUsername(), me->getName(), me->getRole(), "导出日志", path);
            } else {
                std::cout << "导出失败。\n";
            }
        } else {
            if (!Input::confirm("确认清空全部日志？")) continue;
            Logger::clear();
            Logger::write(me->getUsername(), me->getName(), me->getRole(), "清空日志", "");
            std::cout << "已清空。\n";
        }
    }
}

// 系统总览：人数、班级数、科目数、全校平均分图表
void adminOverview(App& app) {
    int students = 0, teachers = 0, admins = 0;
    std::vector<std::string> classes;
    for (const auto& u : app.users) {
        if (u->getRole() == Role::Student) {
            students++;
            const std::string c = u->getClassId();
            if (!c.empty() && std::find(classes.begin(), classes.end(), c) == classes.end())
                classes.push_back(c);
        } else if (u->getRole() == Role::Teacher) teachers++;
        else admins++;
    }
    std::vector<std::string> allIds;
    for (const auto& u : app.users)
        if (u->getRole() == Role::Student) allIds.push_back(u->getUsername());
    auto subs = Report::subjectList(app.scores, allIds);

    std::cout << "\n===== 系统总览 =====\n";
    std::cout << "学生: " << students << " 人   教师: " << teachers << " 人   管理员: " << admins
              << " 人\n";
    std::cout << "班级: " << classes.size() << " 个   科目: " << subs.size() << " 门   成绩记录: "
              << app.scores.size() << " 条\n";

    auto stats = Report::classStats(app.scores, allIds);
    if (!stats.empty()) {
        double sum = 0;
        int n = 0;
        std::vector<std::string> labels;
        std::vector<double> avgs;
        for (const auto& s : stats) {
            sum += s.avg;
            n++;
            labels.push_back(s.subject);
            avgs.push_back(s.avg);
        }
        std::cout << "全校平均分: " << std::fixed << std::setprecision(1) << (sum / n) << "\n";
        Report::barChart("各科全校平均分", labels, avgs);
    }
    Report::scoreDistribution(app.scores, allIds);
}

// 管理员主菜单
void runAdminMenu(App& app, User* me) {
    while (true) {
        me->showMenu();
        int c = -1;
        if (!askInt("请选择操作: ", 0, 4, c)) return;
        if (c == 0) return;
        switch (c) {
            case 1: adminAccounts(app, me); break;
            case 2: adminData(app, me); break;
            case 3: adminLogs(app, me); break;
            case 4: adminOverview(app); break;
        }
    }
}
