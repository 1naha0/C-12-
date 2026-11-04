#pragma once
#include <string>

enum class Role { Student, Teacher, Admin };

// 给屏幕显示用的（中文）
inline std::string roleToString(Role role) {
    if (role == Role::Student) return "学生";
    if (role == Role::Teacher) return "教师";
    if (role == Role::Admin) return "管理员";
    return "未知";
}

// 给写文件用的（英文）
inline std::string roleToFileString(Role role) {
    if (role == Role::Student) return "student";
    if (role == Role::Teacher) return "teacher";
    if (role == Role::Admin) return "admin";
    return "unknown";
}