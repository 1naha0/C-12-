#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <fstream>
#include "User.h"
#include "DataManager.h"
#include "AuthManager.h"
#include "ScoreService.h"

int main() {
    auto users = DataManager::loadUsers("users.txt");
    auto scores = DataManager::loadScores("scores.txt");
    std::cout << "系统启动成功，共加载 " << users.size() << " 个用户。\n";

    User* currentUser = nullptr;
    while (currentUser == nullptr) {
        std::string inputUser, inputPwd;
        std::cout << "\n=== 学生成绩管理系统 ===\n";
        std::cout << "账号: "; std::cin >> inputUser;
        std::cout << "密码: "; std::cin >> inputPwd;

        currentUser = AuthManager::login(users, inputUser, inputPwd);
        if (currentUser == nullptr) {
            std::cout << "账号或密码错误，请重试！\n";
        } else {
            std::cout << "登录成功！欢迎 " << currentUser->getName() << "\n";
        }
    }

    int choice = -1;
    while (choice != 0) {
        currentUser->showMenu();
        std::cout << "请选择操作: "; std::cin >> choice;

        if (choice == 0) break;

        if (currentUser->getRole() == Role::Student) {
            switch (choice) {
                case 1: { // 需求1：账号管理
                    std::cout << "\n===== 账号管理 =====\n";
                    std::cout << "1. 修改密码\n";
                    std::cout << "2. 查看登录记录\n";
                    std::cout << "请选择: ";
                    int sub; std::cin >> sub;

                    if (sub == 1) {
                        std::string oldPwd, newPwd;
                        std::cout << "请输入原密码: "; std::cin >> oldPwd;
                        if (oldPwd != currentUser->getPassword()) {
                            std::cout << "原密码错误！\n";
                        } else {
                            std::cout << "请输入新密码: "; std::cin >> newPwd;
                            currentUser->setPassword(newPwd);
                            DataManager::saveUsers("users.txt", users);
                            std::cout << "密码修改成功！\n";
                        }
                    } else if (sub == 2) {
                        std::cout << "\n===== 登录记录 =====\n";
                        std::cout << "账号状态: 正常 (启用)\n";
                        std::cout << "本次登录: 刚刚 (本机)\n";
                        std::cout << "历史登录: 1 次\n";
                    }
                    break;
                }

                case 2: { // 需求2：个人信息查看（只读）
                    std::cout << "\n===== 个人信息 =====\n";
                    std::cout << "学号: " << currentUser->getUsername() << "\n";
                    std::cout << "姓名: " << currentUser->getName() << "\n";
                    Student* stu = dynamic_cast<Student*>(currentUser);
                    if (stu) {
                        std::cout << "性别: " << stu->getGender() << "\n";
                        std::cout << "年级: " << stu->getGrade() << "\n";
                        std::cout << "班级: " << stu->getClassId() << "\n";
                        std::cout << "电话: " << stu->getPhone() << "\n";
                    }
                    break;
                }

                case 3: { // 需求3：成绩信息查询
                    std::cout << "\n===== 成绩信息 =====\n";
                    double total = 0; int count = 0;
                    for (const auto& s : scores) {
                        if (s.studentId == currentUser->getUsername()) {
                            std::cout << s.subject << ": " << s.value << " (" << s.term << ")\n";
                            total += s.value; count++;
                        }
                    }
                    if (count == 0) {
                        std::cout << "暂无成绩记录。\n";
                    } else {
                        std::cout << "--------------------\n";
                        std::cout << "总分: " << total << "\n";
                        std::cout << "平均分: " << total / count << "\n";
                    }
                    break;
                }

                case 4: { // 需求4：学业数据统计
                    std::cout << "\n===== 学业数据统计 =====\n";
                    double totalGPA = 0; int count = 0;
                    
                    // 1. 计算绩点 (公式：(分数-50)/10，低于60为0)
                    for (const auto& s : scores) {
                        if (s.studentId == currentUser->getUsername()) {
                            double gpa = (s.value >= 60) ? (s.value - 50) / 10.0 : 0.0;
                            totalGPA += gpa; count++;
                        }
                    }
                    if (count > 0) {
                        std::cout << "个人平均绩点: " << totalGPA / count << "\n\n";
                    }

                    // 2. 总分排名
                    std::map<std::string, double> totalScores;
                    for (const auto& s : scores) totalScores[s.studentId] += s.value;
                    std::vector<std::pair<std::string, double>> rankList(totalScores.begin(), totalScores.end());
                    std::sort(rankList.begin(), rankList.end(), [](const auto& a, const auto& b) { return a.second > b.second; });
                    
                    for (int i = 0; i < rankList.size(); i++) {
                        if (rankList[i].first == currentUser->getUsername()) {
                            std::cout << "🏆 总分班级排名: 第 " << (i + 1) << " 名 / " << rankList.size() << "人\n"; 
                            break;
                        }
                    }

                    // 3. 单科排名 (C++)
                    std::string targetSub = "C++";
                    std::vector<std::pair<std::string, double>> subjectRank;
                    for (const auto& s : scores) {
                        if (s.subject == targetSub) subjectRank.push_back({s.studentId, s.value});
                    }
                    std::sort(subjectRank.begin(), subjectRank.end(), [](const auto& a, const auto& b) { return a.second > b.second; });
                    for (int i = 0; i < subjectRank.size(); i++) {
                        if (subjectRank[i].first == currentUser->getUsername()) {
                            std::cout << "📊 " << targetSub << " 单科排名: 第 " << (i + 1) << " 名\n"; 
                            break;
                        }
                    }
                    break;
                }

                case 5: { // 需求5：数据导出
                    std::cout << "请输入要导出的科目 (输入 all 导出全部): ";
                    std::string targetSub; std::cin >> targetSub;

                    std::string filename = currentUser->getUsername() + "_" + targetSub + "_成绩单.txt";
                    std::ofstream outFile(filename);
                    if (!outFile.is_open()) { std::cout << "导出失败！\n"; break; }

                    outFile << "========== " << targetSub << " 成绩报表 ==========\n";
                    outFile << "学号: " << currentUser->getUsername() << " | 姓名: " << currentUser->getName() << "\n";
                    outFile << "----------------------------------\n";
                    outFile << "科目\t\t分数\t\t学期\n";

                    double total = 0; int count = 0;
                    for (const auto& s : scores) {
                        if (s.studentId == currentUser->getUsername()) {
                            if (targetSub == "all" || s.subject == targetSub) {
                                outFile << s.subject << "\t\t" << s.value << "\t\t" << s.term << "\n";
                                total += s.value; count++;
                            }
                        }
                    }
                    if (count > 0) outFile << "----------------------------------\n总分: " << total << "\n";
                    outFile.close();
                    std::cout << "【系统提示】已成功导出至: " << filename << "\n";
                    break;
                }

                case 0:
                    std::cout << "退出登录...\n";
                    break;
                default:
                    std::cout << "无效选项！\n";
                    break;
            }
        }
        else if (currentUser->getRole() == Role::Teacher) {
            switch (choice) {
                case 1: std::cout << "开发中...\n"; break;
                case 2: {
                    std::cout << "\n===== 录入/修改成绩 =====\n";
                    std::string stuId, subject, term; double newScore;
                    std::cout << "学号: "; std::cin >> stuId;
                    std::cout << "科目: "; std::cin >> subject;
                    std::cout << "成绩: "; std::cin >> newScore;
                    if (newScore < 0 || newScore > 100) { std::cout << "非法分数！\n"; break; }
                    
                    bool found = ScoreService::updateScore(scores, stuId, subject, newScore);
                    if (!found) {
                        std::cout << "请输入学期: "; std::cin >> term;
                        ScoreService::updateScore(scores, stuId, subject, newScore, term, true);
                        std::cout << "已新增。\n";
                    } else { std::cout << "已修改。\n"; }
                    DataManager::saveScores("scores.txt", scores);
                    break;
                }
                case 3: std::cout << "开发中...\n"; break;
                default: std::cout << "无效选项！\n"; break;
            }
        }
        else if (currentUser->getRole() == Role::Admin) {
            switch (choice) {
                case 1: {
                    std::cout << "\n1. 查看 2. 新增 3. 禁用 4. 重置密码\n选择: ";
                    int sub; std::cin >> sub;
                    if (sub == 1) {
                        for (const auto& u : users) std::cout << u->getUsername() << " | " << u->getName() << "\n";
                    } else if (sub == 2) {
                        std::string nu, np, nn, nr;
                        std::cout << "账号: "; std::cin >> nu; std::cout << "密码: "; std::cin >> np; 
                        std::cout << "姓名: "; std::cin >> nn; std::cout << "角色(stu/tea): "; std::cin >> nr;
                        if (nr == "student") users.push_back(std::make_unique<Student>(nu, np, nn));
                        else if (nr == "teacher") users.push_back(std::make_unique<Teacher>(nu, np, nn));
                        DataManager::saveUsers("users.txt", users);
                        std::cout << "已保存\n";
                    } else if (sub == 3) {
                        std::string t; std::cout << "目标账号: "; std::cin >> t;
                        for (auto& u : users) if (u->getUsername() == t) u->setEnabled(!u->isEnabled());
                        DataManager::saveUsers("users.txt", users);
                        std::cout << "已修改状态\n";
                    } else if (sub == 4) {
                        std::string t; std::cout << "目标账号: "; std::cin >> t;
                        for (auto& u : users) if (u->getUsername() == t) u->setPassword("123456");
                        DataManager::saveUsers("users.txt", users);
                        std::cout << "已重置为 123456\n";
                    }
                    break;
                }
                default: std::cout << "开发中...\n"; break;
            }
        }
    }

    std::cout << "感谢使用，再见！\n";
    return 0;
}