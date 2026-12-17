// Report.cpp —— 统计、图表（字符画）、导出实现

#include "Report.h"
#include "FileUtil.h"
#include "Logger.h"
#include "TextTable.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>

namespace Report {

// 数字格式化：保留 1 位小数，统计表里到处都用
std::string fmt1(double v) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(1) << v;
    return oss.str();
}

// 把某个班（或全部，classId 为空时）的学生学号捞出来并按学号排序
std::vector<std::string> studentIdsOfClass(const std::vector<std::unique_ptr<User>>& users,
                                           const std::string& classId) {
    std::vector<std::string> ids;
    for (const auto& u : users) {
        if (u->getRole() != Role::Student) continue;
        if (!classId.empty() && u->getClassId() != classId) continue;
        ids.push_back(u->getUsername());
    }
    std::sort(ids.begin(), ids.end());
    return ids;
}

// 求这批学生出现过的所有科目（去重后排序），成绩表/统计表的列就是它
std::vector<std::string> subjectList(const std::vector<Score>& scores,
                                     const std::vector<std::string>& ids) {
    std::vector<std::string> subs;
    for (const auto& s : scores) {
        if (std::find(ids.begin(), ids.end(), s.studentId) == ids.end()) continue;
        if (std::find(subs.begin(), subs.end(), s.subject) == subs.end()) subs.push_back(s.subject);
    }
    std::sort(subs.begin(), subs.end());
    return subs;
}

// 逐科统计：人数、总分、最高/最低、及格/不及格数、及格率
std::vector<ClassStat> classStats(const std::vector<Score>& scores,
                                  const std::vector<std::string>& ids) {
    std::vector<ClassStat> result;
    for (const auto& sub : subjectList(scores, ids)) {
        ClassStat st;
        st.subject = sub;
        double sum = 0;
        st.minScore = 101;
        for (const auto& s : scores) {
            if (s.subject != sub) continue;
            if (std::find(ids.begin(), ids.end(), s.studentId) == ids.end()) continue;
            st.count++;
            sum += s.value;
            st.maxScore = std::max(st.maxScore, s.value);
            st.minScore = std::min(st.minScore, s.value);
            if (s.value >= 60) st.pass++; else st.fail++;
        }
        if (st.count == 0) continue;
        st.avg = sum / st.count;
        st.passRate = 100.0 * st.pass / st.count;
        result.push_back(st);
    }
    return result;
}

// 把上面的统计结果打印成表格（用 TT::pad 对齐）
void printClassStats(const std::vector<ClassStat>& stats) {
    if (stats.empty()) { std::cout << "暂无统计数据。\n"; return; }
    std::cout << TT::pad("科目", 10) << TT::pad("人数", 8) << TT::pad("平均分", 10)
              << TT::pad("最高分", 10) << TT::pad("最低分", 10) << TT::pad("及格", 8)
              << TT::pad("不及格", 10) << "及格率\n";
    std::cout << std::string(78, '-') << "\n";
    for (const auto& s : stats) {
        std::cout << TT::pad(s.subject, 10) << TT::padL(std::to_string(s.count), 8)
                  << TT::padL(fmt1(s.avg), 10) << TT::padL(fmt1(s.maxScore), 10)
                  << TT::padL(fmt1(s.minScore), 10) << TT::padL(std::to_string(s.pass), 8)
                  << TT::padL(std::to_string(s.fail), 10) << fmt1(s.passRate) << "%\n";
    }
}

// 某个学生的总分
double totalOf(const std::vector<Score>& scores, const std::string& id) {
    double t = 0;
    for (const auto& s : scores) if (s.studentId == id) t += s.value;
    return t;
}

// 某个学生的平均分
double averageOf(const std::vector<Score>& scores, const std::string& id) {
    double t = 0; int n = 0;
    for (const auto& s : scores) if (s.studentId == id) { t += s.value; n++; }
    return n ? t / n : 0;
}

// 平均绩点：按分数段换算成 5.0/4.0/3.0... 再求平均
double gpaOf(const std::vector<Score>& scores, const std::string& id) {
    double sum = 0; int n = 0;
    for (const auto& s : scores) {
        if (s.studentId != id) continue;
        sum += (s.value >= 60) ? (s.value - 50) / 10.0 : 0.0;
        n++;
    }
    return n ? sum / n : 0;
}

std::vector<std::pair<std::string, double>> rankByTotal(const std::vector<Score>& scores,
                                                        const std::vector<std::string>& ids,
                                                        bool desc) {
    std::vector<std::pair<std::string, double>> list;
    for (const auto& id : ids) list.push_back({id, totalOf(scores, id)});
    std::sort(list.begin(), list.end(), [desc](const auto& a, const auto& b) {
        return desc ? a.second > b.second : a.second < b.second;
    });
    return list;
}

std::vector<std::pair<std::string, double>> rankBySubject(const std::vector<Score>& scores,
                                                          const std::vector<std::string>& ids,
                                                          const std::string& subject, bool desc) {
    std::vector<std::pair<std::string, double>> list;
    for (const auto& id : ids) {
        double v = -1;
        for (const auto& s : scores)
            if (s.studentId == id && s.subject == subject) { v = s.value; break; }
        if (v >= 0) list.push_back({id, v});
    }
    std::sort(list.begin(), list.end(), [desc](const auto& a, const auto& b) {
        return desc ? a.second > b.second : a.second < b.second;
    });
    return list;
}

// ---------------- 图表 ----------------
// 控制台柱状图：用字符画出来（每格代表的比例由最大值算出）
void barChart(const std::string& title, const std::vector<std::string>& labels,
              const std::vector<double>& values) {
    std::cout << "\n【" << title << "】\n";
    if (values.empty()) { std::cout << "暂无数据。\n"; return; }
    double maxV = 0;
    for (double v : values) maxV = std::max(maxV, v);
    if (maxV <= 0) maxV = 1;
    const int WIDTH = 34;
    for (size_t i = 0; i < values.size(); ++i) {
        int len = static_cast<int>(std::lround(values[i] / maxV * WIDTH));
        std::cout << std::left << std::setw(10) << labels[i] << "|";
        for (int k = 0; k < len; ++k) std::cout << "█";
        std::cout << " " << std::fixed << std::setprecision(1) << values[i] << "\n";
    }
}

// 控制台饼图：按比例分配一圈字符宽度
void pieChart(const std::string& title, const std::vector<std::string>& labels,
              const std::vector<double>& values) {
    std::cout << "\n【" << title << "】\n";
    double total = 0;
    for (double v : values) total += v;
    if (total <= 0) { std::cout << "暂无数据。\n"; return; }

    const char* marks[] = {"@", "#", "*", "+", "o", "."};
    const int W = 54, H = 27;   // 高约为宽的一半，配合字符长宽比看起来是圆
    std::vector<double> acc;
    double run = 0;
    for (double v : values) { run += v / total; acc.push_back(run); }

    for (int y = 0; y < H; ++y) {
        std::string line;
        for (int x = 0; x < W; ++x) {
            double dx = (x + 0.5 - W / 2.0) / (W / 2.0);
            double dy = (y + 0.5 - H / 2.0) / (H / 2.0);
            double r = std::sqrt(dx * dx + dy * dy);
            if (r > 1.02) { line += ' '; continue; }
            if (r > 0.90) { line += '-'; continue; }
            double ang = std::atan2(-dy, dx);
            if (ang < 0) ang += 6.283185307179586;
            double frac = ang / 6.283185307179586;
            size_t idx = 0;
            while (idx < acc.size() && frac > acc[idx]) idx++;
            if (idx >= values.size()) idx = values.size() - 1;
            line += marks[idx % 6];
        }
        std::cout << "  " << line << "\n";
    }
    std::cout << "\n  图例：\n";
    for (size_t i = 0; i < labels.size(); ++i) {
        std::cout << "   " << marks[i % 6] << " " << std::left << std::setw(12) << labels[i]
                  << std::fixed << std::setprecision(1) << values[i] << " ("
                  << std::setprecision(1) << (100.0 * values[i] / total) << "%)\n";
    }
}

// 分数段分布：<60 / 60-69 / 70-79 / 80-89 / 90-100 各多少人
void scoreDistribution(const std::vector<Score>& scores, const std::vector<std::string>& ids) {
    const char* names[] = {"90-100", "80-89", "70-79", "60-69", "0-59"};
    std::vector<double> cnt(5, 0);
    int total = 0;
    for (const auto& s : scores) {
        if (std::find(ids.begin(), ids.end(), s.studentId) == ids.end()) continue;
        total++;
        if (s.value >= 90) cnt[0]++;
        else if (s.value >= 80) cnt[1]++;
        else if (s.value >= 70) cnt[2]++;
        else if (s.value >= 60) cnt[3]++;
        else cnt[4]++;
    }
    if (total == 0) { std::cout << "暂无成绩数据。\n"; return; }

    std::vector<std::string> labels(names, names + 5);
    barChart("成绩分数段分布（人次）", labels, cnt);
    pieChart("各分数段占比", labels, cnt);
}

// ---------------- 导出 ----------------
// 确保 exports/ 目录存在（导出前调用）
bool ensureExportDir() {
    std::error_code ec;
    std::filesystem::create_directories("exports", ec);
    return std::filesystem::exists("exports");
}

// 生成导出文件名：exports/<tag>_<时间戳>.txt
std::string exportPath(const std::string& tag) {
    return "exports/" + Logger::stamp() + "_" + tag + ".txt";
}

// 把若干行文本写到文件（UTF-8 路径由 FileUtil 处理）
bool saveLines(const std::string& path, const std::vector<std::string>& lines) {
    std::ofstream out;
    if (!FileUtil::openOut(path, out)) return false;
    for (const auto& l : lines) out << l << "\n";
    return true;
}

}  // namespace Report
