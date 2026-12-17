// User.h —— 用户类族：基类 User + 学生/教师/管理员三个派生类

#pragma once
#include <iostream>
#include <string>
#include "Role.h"

// 用户基类：三类角色的公共信息 + 纯虚菜单接口
class User {
protected:
    std::string username_;
    std::string password_;
    std::string name_;
    Role role_;
    bool enabled_;

public:
    User(std::string username, std::string password, std::string name,
        Role role, bool enabled = true)
        : username_(std::move(username)), password_(std::move(password)),
          name_(std::move(name)), role_(role), enabled_(enabled) {}

    virtual ~User() = default;

    // 纯虚函数：User 不能直接实例化，必须由 Student/Teacher/Admin 实现
    virtual void showMenu() const = 0;
    // 所属班级：学生返回自己班级，教师返回所辖班级，管理员返回空
    virtual std::string getClassId() const { return ""; }

    std::string getUsername() const { return username_; }
    std::string getPassword() const { return password_; }
    std::string getName() const { return name_; }
    Role getRole() const { return role_; }
    bool isEnabled() const { return enabled_; }

    void setPassword(const std::string& pwd) { password_ = pwd; }
    void setEnabled(bool e) { enabled_ = e; }
    void setName(const std::string& n) { name_ = n; }
};

// 学生：只读权限；比基类多 4 个字段，getClassId 覆盖成自己所在班级
class Student : public User {
private:
    std::string gender_;   // 性别
    std::string grade_;    // 年级
    std::string classId_;  // 班级
    std::string phone_;    // 联系方式

public:
    Student(std::string username, std::string password, std::string name, bool enabled,
            std::string gender, std::string grade, std::string classId, std::string phone)
        : User(std::move(username), std::move(password), std::move(name), Role::Student, enabled),
          gender_(std::move(gender)), grade_(std::move(grade)),
          classId_(std::move(classId)), phone_(std::move(phone)) {}

    std::string getGender() const { return gender_; }
    std::string getGrade() const { return grade_; }
    std::string getClassId() const override { return classId_; }
    std::string getPhone() const { return phone_; }

    void setGender(const std::string& v) { gender_ = v; }
    void setGrade(const std::string& v) { grade_ = v; }
    void setClassId(const std::string& v) { classId_ = v; }
    void setPhone(const std::string& v) { phone_ = v; }

    void showMenu() const override {
        std::cout << "\n===== 学生菜单 =====\n";
        std::cout << "1. 账号管理 (修改密码/登录记录)\n";
        std::cout << "2. 个人信息查看\n";
        std::cout << "3. 成绩信息查询\n";
        std::cout << "4. 学业数据统计 (绩点/排名)\n";
        std::cout << "5. 数据导出 (全部/单科)\n";
        std::cout << "0. 退出登录\n";
        std::cout << "====================\n";
    }
};

// 教师（班主任）：classId_ 是“所辖班级”，决定了这个老师能看到哪个班的学生和成绩
class Teacher : public User {
private:
    std::string classId_;  // 所辖班级（班主任班级）

public:
    Teacher(std::string username, std::string password, std::string name, bool enabled = true,
            std::string classId = "")
        : User(std::move(username), std::move(password), std::move(name), Role::Teacher, enabled),
          classId_(std::move(classId)) {}

    std::string getClassId() const override { return classId_; }
    void setClassId(const std::string& v) { classId_ = v; }

    void showMenu() const override {
        std::cout << "\n===== 教师菜单（" << (classId_.empty() ? "未分配班级" : classId_) << "）=====\n";
        std::cout << "1. 账号管理 (修改密码/登录记录)\n";
        std::cout << "2. 学生信息管理 (查询/检索/编辑)\n";
        std::cout << "3. 成绩管理 (录入/修改/批量导入)\n";
        std::cout << "4. 学业排名管理\n";
        std::cout << "5. 班级数据统计 (含图表)\n";
        std::cout << "6. 数据导出备份\n";
        std::cout << "0. 退出登录\n";
        std::cout << "==============================\n";
    }
};

// 超级管理员：没有额外数据，权限最大；getClassId 用基类的默认空串（表示不限班级）
class Admin : public User {
public:
    Admin(std::string username, std::string password, std::string name, bool enabled = true)
        : User(std::move(username), std::move(password), std::move(name), Role::Admin, enabled) {}

    void showMenu() const override {
        std::cout << "\n===== 管理员菜单 =====\n";
        std::cout << "1. 全局账号管理\n";
        std::cout << "2. 全量数据管理\n";
        std::cout << "3. 操作日志\n";
        std::cout << "4. 系统总览\n";
        std::cout << "0. 退出登录\n";
        std::cout << "=========================\n";
    }
};
