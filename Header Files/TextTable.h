#pragma once
// 控制台表格对齐：中文占 2 列、英文占 1 列，std::setw 按字节算会错位
#include <string>

namespace TT {

inline size_t u8len(const std::string& s) {
    size_t n = 0;
    for (unsigned char c : s)
        if ((c & 0xC0) != 0x80) ++n;
    return n;
}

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

inline std::string pad(const std::string& s, size_t width) {   // 左对齐（末尾留 1 列间隔）
    size_t w = dispWidth(s);
    if (w >= width) return s + " ";
    return s + std::string(width - w, ' ') + " ";
}

inline std::string padL(const std::string& s, size_t width) {  // 右对齐（末尾留 1 列间隔）
    size_t w = dispWidth(s);
    if (w >= width) return " " + s;
    return std::string(width - w, ' ') + s + " ";
}

}  // namespace TT
