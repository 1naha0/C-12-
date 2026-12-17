// Score.h —— 成绩记录结构体

#pragma once
#include <string>

// 一条成绩记录：学号 + 科目 + 分数 + 学期。
// 用 struct 而不是 class，是因为它只是纯数据聚合，没有行为
struct Score {
    std::string studentId;
    std::string subject;
    double value;
    std::string term;
};