#pragma once
#include <vector>
#include <memory>
#include <string>
#include "User.h"

class AuthManager {
public:
    static User* login(const std::vector<std::unique_ptr<User>>& users, 
        const std::string& inputUsername, const std::string& inputPassword);
};