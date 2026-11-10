#include "DataManager.h"
#include <fstream>
#include <sstream>
#include <iostream>

std::vector<std::unique_ptr<User>> DataManager::loadUsers(const std::string& filename) {
    std::vector<std::unique_ptr<User>> users;
    std::ifstream file(filename);
    if (!file.is_open()) return users;
    std::string line;
    while (std::getline(file, line)) {
        if (line.empty()) continue; // 跳过空行
        std::stringstream ss(line);
        std::string username, password, name, roleStr, enabledStr;
        std::getline(ss, username, ',');
        std::getline(ss, password, ',');
        std::getline(ss, name, ',');
        std::getline(ss, roleStr, ',');
        std::getline(ss, enabledStr, ',');
        bool enabled = (enabledStr == "1");

        if (roleStr == "student") {
            // 学生：继续读取后 4 个字段
            std::string gender, grade, classId, phone;
            std::getline(ss, gender, ',');
            std::getline(ss, grade, ',');
            std::getline(ss, classId, ',');
            std::getline(ss, phone, ',');
            
            users.push_back(std::make_unique<Student>(username, password, name, enabled, gender, grade, classId, phone));
        }
        else if (roleStr == "teacher") {
            // 教师：第 6 段是可选的“所辖班级”
            std::string classId;
            if (!std::getline(ss, classId, ',')) classId.clear();
            users.push_back(std::make_unique<Teacher>(username, password, name, enabled, classId));
        }
        else if (roleStr == "admin") {
            users.push_back(std::make_unique<Admin>(username, password, name, enabled));
        }
    }
    return users;
}

void DataManager::saveUsers(const std::string& filename, const std::vector<std::unique_ptr<User>>& users) {
    std::ofstream file(filename);
    if (!file.is_open()) return;

    for (const auto& u : users) {
        // 先写入公共的 5 个字段
        file << u->getUsername() << ","
             << u->getPassword() << ","
             << u->getName() << ","
             << roleToFileString(u->getRole()) << ","
             << (u->isEnabled() ? "1" : "0");

        // 如果是学生，追加写入特有的 4 个字段
        if (u->getRole() == Role::Student) {
            // 向下转型，拿取学生特有的数据
            Student* stu = dynamic_cast<Student*>(u.get());
            if (stu) {
                file << "," << stu->getGender() 
                     << "," << stu->getGrade() 
                     << "," << stu->getClassId() 
                     << "," << stu->getPhone();
            }
        }
        // 教师追加“所辖班级”
        else if (u->getRole() == Role::Teacher) {
            file << "," << u->getClassId();
        }
        
        // 写完一整行，换行
        file << "\n";
    }
}

std::vector<Score> DataManager::loadScores(const std::string& filename) {
    std::vector<Score> scores;
    std::ifstream file(filename);
    if (!file.is_open()) return scores;
    std::string line;
    while (std::getline(file, line)) {
        if (line.empty()) continue;
        std::stringstream ss(line);
        std::string scoreStr;
        Score s;
        std::getline(ss, s.studentId, ',');
        std::getline(ss, s.subject, ',');
        std::getline(ss, scoreStr, ',');
        std::getline(ss, s.term, ',');
        
        try {
            s.value = std::stod(scoreStr);
            scores.push_back(s);
        } catch (...) {
            // 如果文件格式坏了，跳过错误行，防止崩溃
        }
    }
    return scores;
}

void DataManager::saveScores(const std::string& filename, const std::vector<Score>& scores) {
    std::ofstream file(filename);
    if (!file.is_open()) return;
    for (const auto& s : scores) {
        file << s.studentId << "," << s.subject << "," << s.value << "," << s.term << "\n";
    }
}