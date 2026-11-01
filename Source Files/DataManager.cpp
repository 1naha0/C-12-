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
        std::stringstream ss(line);
        std::string username, password, name, roleStr, enabledStr;
        std::getline(ss, username, ',');
        std::getline(ss, password, ',');
        std::getline(ss, name, ',');
        std::getline(ss, roleStr, ',');
        std::getline(ss, enabledStr, ',');
        bool enabled = (enabledStr == "1");
        if (roleStr == "student") users.push_back(std::make_unique<Student>(username, password, name, enabled));
        else if (roleStr == "teacher") users.push_back(std::make_unique<Teacher>(username, password, name, enabled));
        else if (roleStr == "admin") users.push_back(std::make_unique<Admin>(username, password, name, enabled));
    }
    return users;
}

void DataManager::saveUsers(const std::string& filename, const std::vector<std::unique_ptr<User>>& users) {
    std::ofstream file(filename);
    if (!file.is_open()) return;
    for (const auto& u : users) {
        file << u->getUsername() << "," << u->getPassword() << "," << u->getName() << ","
             << roleToString(u->getRole()) << "," << (u->isEnabled() ? "1" : "0") << "\n";
    }
}

std::vector<Score> DataManager::loadScores(const std::string& filename) {
    std::vector<Score> scores;
    std::ifstream file(filename);
    if (!file.is_open()) return scores;
    std::string line;
    while (std::getline(file, line)) {
        std::stringstream ss(line);
        std::string scoreStr;
        Score s;
        std::getline(ss, s.studentId, ',');
        std::getline(ss, s.subject, ',');
        std::getline(ss, scoreStr, ',');
        std::getline(ss, s.term, ',');
        s.value = std::stod(scoreStr);
        scores.push_back(s);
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