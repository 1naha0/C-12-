// FileUtil.h —— UTF-8 路径转宽字符路径，解决中文路径打不开文件

#pragma once
// 文件路径工具：把 UTF-8 字符串转成 Windows 能正确识别的宽字符路径
// （否则中文文件名在 ofstream/ifstream 里会打不开）
#include <filesystem>
#include <fstream>
#include <string>

#ifdef _WIN32
#include <windows.h>
#endif

// ============ 路径工具 ============
// std::ifstream/ofstream 在 Windows 上收窄字符串路径时按 ANSI 处理，
// 中文路径会打不开；这里先转成宽字符路径再交给 filesystem
namespace FileUtil {

// UTF-8 -> 宽字符（MultiByteToWideChar）
inline std::filesystem::path pathOf(const std::string& utf8) {
#ifdef _WIN32
    if (utf8.empty()) return std::filesystem::path();

    const int srcLen = static_cast<int>(utf8.size());
    int n = MultiByteToWideChar(CP_UTF8, 0, utf8.data(), srcLen, nullptr, 0);
    if (n <= 0) return std::filesystem::path();

    std::wstring w(static_cast<size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, utf8.data(), srcLen, w.data(), n);
    return std::filesystem::path(w);
#else
    return std::filesystem::u8path(utf8);
#endif
}

// 用转换后的路径打开输入文件，返回是否成功
inline bool openIn(const std::string& path, std::ifstream& in) {
    in.open(pathOf(path));
    return in.is_open();
}

inline bool openOut(const std::string& path, std::ofstream& out, bool append = false) {
    out.open(pathOf(path), append ? (std::ios::out | std::ios::app) : std::ios::out);
    return out.is_open();
}

}  // namespace FileUtil
