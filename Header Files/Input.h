// Input.h —— 控制台输入封装（getline 统一读、EOF 防护、范围校验）

#pragma once
// 控制台输入工具：统一用 getline 读取，避免 cin >> 与 getline 混用导致的错乱
#include <iostream>
#include <string>
#include <limits>
#include <cctype>

// ============ 控制台输入封装 ============
// 统一用 getline 读一行，避免 cin >> 和 getline 混用时残留换行符的老坑
namespace Input {

// 去掉首尾空白
inline std::string trim(const std::string& s) {
    size_t b = s.find_first_not_of(" \t\r\n");
    if (b == std::string::npos) return "";
    size_t e = s.find_last_not_of(" \t\r\n");
    return s.substr(b, e - b + 1);
}

// 读一行；遇到 EOF 返回 false（调用方据此退出，避免死循环）
inline bool readLine(const std::string& prompt, std::string& out) {
    std::cout << prompt;
    std::cout.flush();
    if (!std::getline(std::cin, out)) return false;
    out = trim(out);
    return true;
}

// 说明：返回 false 只表示“输入流结束(EOF)”；格式不对时返回 true，
// 但把 out 置成极大/极小值，交给调用方做范围检查后重新询问。
inline bool readInt(const std::string& prompt, int& out) {
    std::string s;
    if (!readLine(prompt, s)) return false;
    try {
        size_t pos = 0;
        int v = std::stoi(s, &pos);
        if (pos != s.size()) { out = -2147483647; return true; }
        out = v;
        return true;
    } catch (...) {
        out = -2147483647;
        return true;
    }
}

inline bool readDouble(const std::string& prompt, double& out) {
    std::string s;
    if (!readLine(prompt, s)) return false;
    try {
        size_t pos = 0;
        double v = std::stod(s, &pos);
        if (pos != s.size()) { out = -1e18; return true; }
        out = v;
        return true;
    } catch (...) {
        out = -1e18;
        return true;
    }
}

// 反复询问，直到输入合法整数
inline int askInt(const std::string& prompt, int lo, int hi) {
    int v = 0;
    while (true) {
        if (!readInt(prompt, v)) return lo - 1;   // EOF / 非法：交给调用方判断
        if (v >= lo && v <= hi) return v;
        std::cout << "输入无效，请输入 " << lo << "~" << hi << " 之间的数字。\n";
    }
}

// 反复询问，直到得到非空字符串
inline std::string askLine(const std::string& prompt) {
    std::string s;
    while (true) {
        if (!readLine(prompt, s)) return "";
        if (!s.empty()) return s;
        std::cout << "输入不能为空。\n";
    }
}

inline bool confirm(const std::string& prompt) {
    std::string s;
    if (!readLine(prompt + " (y/n): ", s)) return false;
    return s == "y" || s == "Y" || s == "yes" || s == "YES";
}

// 暂停，等用户按回车（Windows 控制台避免窗口一闪而过）
inline void pause() {
    std::cout << "\n按回车键继续...";
    std::string s;
    std::getline(std::cin, s);
}

}  // namespace Input
