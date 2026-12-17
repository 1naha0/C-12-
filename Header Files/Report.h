// Report.h —— 统计与报表：单科统计结构 + 报表函数声明

#pragma once
#include <memory>
#include <string>
#include <vector>
#include "Score.h"
#include "User.h"

// 控制台与文件输出统一按 UTF-8 处理，中文路径由 FileUtil 转换

// 单科统计结果
struct ClassStat {
    std::string subject;
    int count = 0;
    double avg = 0, maxScore = 0, minScore = 0;
    int pass = 0, fail = 0;
    double passRate = 0;
};

// 报表与统计模块：数据准备 → 统计 → 图表 → 导出，
// 全部与界面无关，所以 Qt 版可以直接复用
namespace Report {

// ---- 数据准备 ----
std::vector<std::string> studentIdsOfClass(const std::vector<std::unique_ptr<User>>& users,
                                           const std::string& classId);
std::vector<std::string> subjectList(const std::vector<Score>& scores,
                                     const std::vector<std::string>& ids);

// ---- 统计 ----
std::vector<ClassStat> classStats(const std::vector<Score>& scores,
                                  const std::vector<std::string>& ids);
void printClassStats(const std::vector<ClassStat>& stats);

double totalOf(const std::vector<Score>& scores, const std::string& id);
double averageOf(const std::vector<Score>& scores, const std::string& id);
double gpaOf(const std::vector<Score>& scores, const std::string& id);  // 平均绩点

// 按总分/平均分/单科排名，desc=true 为降序
std::vector<std::pair<std::string, double>> rankByTotal(const std::vector<Score>& scores,
                                                        const std::vector<std::string>& ids,
                                                        bool desc);
std::vector<std::pair<std::string, double>> rankBySubject(const std::vector<Score>& scores,
                                                          const std::vector<std::string>& ids,
                                                          const std::string& subject, bool desc);

// ---- 图表（控制台） ----
void barChart(const std::string& title, const std::vector<std::string>& labels,
              const std::vector<double>& values);
void pieChart(const std::string& title, const std::vector<std::string>& labels,
              const std::vector<double>& values);
void scoreDistribution(const std::vector<Score>& scores, const std::vector<std::string>& ids);

// ---- 导出 ----
bool ensureExportDir();
std::string exportPath(const std::string& tag);
bool saveLines(const std::string& path, const std::vector<std::string>& lines);

}  // namespace Report
