#include "AuthManager.h"
#include <iostream>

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