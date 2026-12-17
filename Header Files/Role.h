// Role.h —— 角色枚举与中英文转换（显示用中文，存储用英文）

#pragma once
#include <string>

// 角色枚举：用 enum class（强类型枚举），避免和 int 隐式互转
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