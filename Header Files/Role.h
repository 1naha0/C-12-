#pragma once
#include <string>

enum class Role { Student, Teacher, Admin };

inline std::string roleToString(Role role) {
    if (role == Role::Student) return "学生";
    if (role == Role::Teacher) return "教师";
    if (role == Role::Admin) return "管理员";
    return "未知";
}