#pragma once
// 文件路径工具：把 UTF-8 字符串转成 Windows 能正确识别的宽字符路径
// （否则中文文件名在 ofstream/ifstream 里会打不开）
#include <filesystem>
#include <fstream>
#include <string>

#ifdef _WIN32
#include <windows.h>
#endif

namespace FileUtil {

inline std::filesystem::path pathOf(const std::string& utf8) {
#ifdef _WIN32
    int n = MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, nullptr, 0);
    if (n <= 0) return std::filesystem::path(utf8);
    std::wstring w(static_cast<size_t>(n - 1), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, w.data(), n);
    return std::filesystem::path(w);
#else
    return std::filesystem::u8path(utf8);
#endif
}

inline bool openIn(const std::string& path, std::ifstream& in) {
    in.open(pathOf(path));
    return in.is_open();
}

inline bool openOut(const std::string& path, std::ofstream& out, bool append = false) {
    out.open(pathOf(path), append ? (std::ios::out | std::ios::app) : std::ios::out);
    return out.is_open();
}

}  // namespace FileUtil
