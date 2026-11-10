#include "Logger.h"
#include "FileUtil.h"
#include <ctime>
#include <fstream>
#include <iostream>
#include <sstream>

namespace {
std::string g_file = "logs.txt";

std::string two(int v) {
    return (v < 10 ? "0" : "") + std::to_string(v);
}
}  // namespace

std::string Logger::now() {
    std::time_t t = std::time(nullptr);
    std::tm lt{};
#ifdef _WIN32
    localtime_s(&lt, &t);
#else
    localtime_r(&t, &lt);
#endif
    return std::to_string(lt.tm_year + 1900) + "-" + two(lt.tm_mon + 1) + "-" + two(lt.tm_mday) +
           " " + two(lt.tm_hour) + ":" + two(lt.tm_min) + ":" + two(lt.tm_sec);
}

std::string Logger::stamp() {
    std::time_t t = std::time(nullptr);
    std::tm lt{};
#ifdef _WIN32
    localtime_s(&lt, &t);
#else
    localtime_r(&t, &lt);
#endif
    return std::to_string(lt.tm_year + 1900) + two(lt.tm_mon + 1) + two(lt.tm_mday) + "_" +
           two(lt.tm_hour) + two(lt.tm_min) + two(lt.tm_sec);
}

void Logger::init(const std::string& filename) {
    g_file = filename;
}

const std::string& Logger::file() {
    return g_file;
}

std::string LogEntry::toLine() const {
    return time + "|" + account + "|" + name + "|" + role + "|" + action + "|" + detail;
}

LogEntry LogEntry::fromLine(const std::string& line) {
    LogEntry e;
    std::stringstream ss(line);
    std::string* fields[] = {&e.time, &e.account, &e.name, &e.role, &e.action, &e.detail};
    for (int i = 0; i < 6; ++i) {
        if (!std::getline(ss, *fields[i], '|')) {
            // 字段不足时补空，保证不崩溃
            for (int j = i; j < 6; ++j) fields[j]->clear();
            break;
        }
    }
    return e;
}

void Logger::write(const std::string& account, const std::string& name, Role role,
                   const std::string& action, const std::string& detail) {
    LogEntry e;
    e.time = now();
    e.account = account;
    e.name = name;
    e.role = roleToString(role);
    e.action = action;
    e.detail = detail;

    std::ofstream out(g_file, std::ios::app);
    if (out.is_open()) out << e.toLine() << "\n";
}

std::vector<LogEntry> Logger::loadAll() {
    std::vector<LogEntry> list;
    std::ifstream in(g_file);
    if (!in.is_open()) return list;
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty()) list.push_back(LogEntry::fromLine(line));
    }
    return list;
}

std::vector<LogEntry> Logger::query(const std::string& account, const std::string& action) {
    std::vector<LogEntry> res;
    for (const auto& e : loadAll()) {
        if (!account.empty() && e.account != account) continue;
        if (!action.empty() && e.action != action) continue;
        res.push_back(e);
    }
    return res;
}

std::vector<LogEntry> Logger::tail(size_t n) {
    auto all = loadAll();
    if (all.size() <= n) return all;
    return std::vector<LogEntry>(all.end() - static_cast<long long>(n), all.end());
}

bool Logger::exportTo(const std::string& path, const std::vector<LogEntry>& entries) {
    std::ofstream out;
    if (!FileUtil::openOut(path, out)) return false;
    out << "时间|账号|姓名|角色|操作|详情\n";
    for (const auto& e : entries) out << e.toLine() << "\n";
    return true;
}

void Logger::clear() {
    std::ofstream out(g_file, std::ios::trunc);
    out << "";
}
