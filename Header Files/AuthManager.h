// AuthManager.h —— 认证层：登录校验声明

#pragma once
#include <vector>
#include <memory>
#include <string>
#include "User.h"

// 认证层：登录校验。返回裸指针 User*（指向 users 里的对象，不转移所有权）
class AuthManager {
public:
    static User* login(const std::vector<std::unique_ptr<User>>& users, 
        const std::string& inputUsername, const std::string& inputPassword);
};