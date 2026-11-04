#pragma once
#include <vector>
#include <memory>
#include <string>
#include "User.h"
#include "Score.h"

class DataManager {
public:
    static std::vector<std::unique_ptr<User>> loadUsers(const std::string& filename);
    static void saveUsers(const std::string& filename,
         const std::vector<std::unique_ptr<User>>& users);
    static std::vector<Score> loadScores(const std::string& filename);
    static void saveScores(const std::string& filename, 
        const std::vector<Score>& scores);
};