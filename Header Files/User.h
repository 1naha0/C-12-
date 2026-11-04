#pragma once
#include <iostream>
#include <string>
#include "Role.h"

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
        : username_(username), password_(password), name_(name),
        role_(role), enabled_(enabled) {}

    virtual ~User() = default;
    virtual void showMenu() const = 0;

    std::string getUsername() const { return username_; }
    std::string getPassword() const { return password_; }
    std::string getName() const { return name_; }
    Role getRole() const { return role_; }
    bool isEnabled() const { return enabled_; }

    void setPassword(const std::string& pwd) { password_ = pwd; }
    void setEnabled(bool e) { enabled_ = e; }
};

class Student : public User {
private:
    std::string gender_;   // 性别
    std::string grade_;    // 年级
    std::string classId_;  // 班级
    std::string phone_;    // 联系方式

public:
    // 构造函数接收 8 个参数
    Student(std::string username, std::string password, std::string name, bool enabled,
            std::string gender, std::string grade, std::string classId, std::string phone)
        : User(username, password, name, Role::Student, enabled),
          gender_(gender), grade_(grade), classId_(classId), phone_(phone) {}

    std::string getGender() const { return gender_; }
    std::string getGrade() const { return grade_; }
    std::string getClassId() const { return classId_; }
    std::string getPhone() const { return phone_; }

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
class Teacher : public User {
public:
    Teacher(std::string username, std::string password, std::string name, bool enabled = true)
        : User(username, password, name, Role::Teacher, enabled) {}
    void showMenu() const override {
        std::cout << "\n===== 教师菜单 =====\n1. 管理学生信息\n2. 录入/修改成绩\n3. 查看班级统计\n0. 退出\n====================\n";
    }
};

class Admin : public User {
public:
    Admin(std::string username, std::string password, std::string name, bool enabled = true)
        : User(username, password, name, Role::Admin, enabled) {}
    void showMenu() const override {
        std::cout << "\n===== 管理员菜单 =====\n1. 全局账号管理\n2. 系统权限管控\n3. 全量数据管理\n0. 退出\n=========================\n";
    }
};