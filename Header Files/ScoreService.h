// ScoreService.h —— 成绩修改（四个重载版本）声明

#pragma once
#include <vector>
#include <string>
#include "Score.h"

// 成绩修改业务：同一函数名 4 个版本 —— 这是“函数重载”的演示，
// 重载在编译期按参数类型/个数决定调用哪一个（和虚函数的重写不同）
namespace ScoreService {
    void updateScore(Score& sc, double newScore);
    void updateScore(std::vector<Score>& scores, int index, double newScore);
    bool updateScore(std::vector<Score>& scores, const std::string& studentId,
         const std::string& subject, double newScore);
    bool updateScore(std::vector<Score>& scores, const std::string& studentId,
         const std::string& subject, double newScore, 
         const std::string& term, bool createIfMissing);
}