// Logger.h —— 操作日志：LogEntry 结构 + Logger 类声明

#pragma once
#include <string>
#include <vector>
#include "Role.h"

// 一条操作日志
struct LogEntry {
    std::string time;     // 2026-11-10 22:15:03
    std::string account;  // 账号
    std::string name;     // 姓名
    std::string role;     // 学生/教师/管理员
    std::string action;   // 登录、修改密码、录入成绩...
    std::string detail;   // 具体内容

    std::string toLine() const;
    static LogEntry fromLine(const std::string& line);
};

// 日志系统：追加写入 logs.txt，支持检索、导出、清空
class Logger {
public:
    static void init(const std::string& filename);
    static const std::string& file();

    static void write(const std::string& account, const std::string& name, Role role,
                      const std::string& action, const std::string& detail = "");

    static std::vector<LogEntry> loadAll();
    static std::vector<LogEntry> query(const std::string& account, const std::string& action = "");
    static std::vector<LogEntry> tail(size_t n);

    static bool exportTo(const std::string& path, const std::vector<LogEntry>& entries);
    static void clear();

    static std::string now();
    static std::string stamp();  // 用于文件名的 20261110_221503
};
