// TextTable.h —— 控制台表格按“显示宽度”对齐（中文占 2 列）

#pragma once
// 控制台表格对齐：中文占 2 列、英文占 1 列，std::setw 按字节算会错位
#include <string>

// ============ 控制台表格对齐 ============
// std::setw 按“字节”补齐，一个汉字占 3 字节但显示 2 列，
// 所以中英混排会用 setw 表格歪掉；这里按“显示宽度”自己补空格
namespace TT {

// 数 UTF-8 字符个数（跳过续字节 10xxxxxx）
inline size_t u8len(const std::string& s) {
    size_t n = 0;
    for (unsigned char c : s)
        if ((c & 0xC0) != 0x80) ++n;
    return n;
}

// 算显示宽度：先按 UTF-8 解出 Unicode 码点，再判断是否“宽字符”(占 2 列)。
// 区间覆盖了中日韩文字、全角标点等常见情况
inline size_t dispWidth(const std::string& s) {
    size_t w = 0;
    for (size_t i = 0; i < s.size();) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        unsigned cp = 0;
        int len = 1;
        if (c < 0x80) {
            cp = c;
            len = 1;
        } else if ((c >> 5) == 0x6) {
            cp = c & 0x1F;
            len = 2;
        } else if ((c >> 4) == 0xE) {
            cp = c & 0x0F;
            len = 3;
        } else {
            cp = c & 0x07;
            len = 4;
        }
        for (int k = 1; k < len && i + k < s.size(); ++k)
            cp = (cp << 6) | (static_cast<unsigned char>(s[i + k]) & 0x3F);

        bool wide = (cp >= 0x1100 && cp <= 0x115F) || (cp >= 0x2E80 && cp <= 0xA4CF) ||
                    (cp >= 0xAC00 && cp <= 0xD7A3) || (cp >= 0xF900 && cp <= 0xFAFF) ||
                    (cp >= 0xFE30 && cp <= 0xFE6F) || (cp >= 0xFF00 && cp <= 0xFF60) ||
                    (cp >= 0xFFE0 && cp <= 0xFFE6);
        w += wide ? 2 : 1;
        i += len;
    }
    return w;
}

// 左对齐：不足 width 补空格，末尾多留 1 列作为间隔
inline std::string pad(const std::string& s, size_t width) {   // 左对齐（末尾留 1 列间隔）
    size_t w = dispWidth(s);
    if (w >= width) return s + " ";
    return s + std::string(width - w, ' ') + " ";
}

// 右对齐：数字列用它，看起来更整齐
inline std::string padL(const std::string& s, size_t width) {  // 右对齐（末尾留 1 列间隔）
    size_t w = dispWidth(s);
    if (w >= width) return " " + s;
    return std::string(width - w, ' ') + s + " ";
}

}  // namespace TT
