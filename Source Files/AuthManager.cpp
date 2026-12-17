// AuthManager.cpp —— 登录校验实现

#include "AuthManager.h"
#include <iostream>

// 登录：线性扫描用户表，账号密码都对上再检查“是否被禁用”。
// 全对返回指向该对象的指针，否则返回 nullptr（不用异常，登录失败是正常分支）
User* AuthManager::login(const std::vector<std::unique_ptr<User>>& users, const std::string& inputUsername, const std::string& inputPassword) {
    for (const auto& user : users) {
        if (user->getUsername() == inputUsername && user->getPassword() == inputPassword) {
            if (!user->isEnabled()) {
                std::cout << "该账号已被禁用！\n";
                return nullptr;
            }
            return user.get();
        }
    }
    return nullptr;
}