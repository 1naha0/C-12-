// DataManager.h —— 数据访问层：users.txt / scores.txt 的读写声明

#pragma once
#include <vector>
#include <memory>
#include <string>
#include "User.h"
#include "Score.h"

// 数据访问层：只负责 txt <-> 内存对象 的转换，不掺业务逻辑。
// 全部是 static 函数，相当于一个“命名空间 + 类”的写法
class DataManager {
public:
    static std::vector<std::unique_ptr<User>> loadUsers(const std::string& filename);
    static void saveUsers(const std::string& filename,
         const std::vector<std::unique_ptr<User>>& users);
    static std::vector<Score> loadScores(const std::string& filename);
    static void saveScores(const std::string& filename, 
        const std::vector<Score>& scores);
};