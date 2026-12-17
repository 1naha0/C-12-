// ScoreService.cpp —— 四个 updateScore 重载实现

#include "ScoreService.h"
#include <iostream>

// 四个 updateScore 是“函数重载”：同名、参数列表不同，编译期决定调哪个
namespace ScoreService {
    // 版本 1：改单条记录（直接拿到引用）
    void updateScore(Score& sc, double newScore) {
        sc.value = newScore;
    }

    // 版本 2：按下标改，带越界检查
    void updateScore(std::vector<Score>& scores, int index, double newScore) {
        if (index >= 0 && index < static_cast<int>(scores.size())) {
            scores[index].value = newScore;
        } else {
            std::cout << "下标越界！\n";
        }
    }

    // 版本 3：按“学号 + 科目”定位，找不到返回 false
    bool updateScore(std::vector<Score>& scores, const std::string& studentId, const std::string& subject, double newScore) {
        for (auto& s : scores) {
            if (s.studentId == studentId && s.subject == subject) {
                s.value = newScore;
                return true;
            }
        }
        return false;
    }

    // 版本 4：定位不到时可以新建一条（批量导入用）；createIfMissing 控制这个行为
    bool updateScore(std::vector<Score>& scores, const std::string& studentId, const std::string& subject, double newScore, const std::string& term, bool createIfMissing) {
        for (auto& s : scores) {
            if (s.studentId == studentId && s.subject == subject) {
                s.value = newScore;
                return true;
            }
        }
        if (createIfMissing) {
            scores.push_back({studentId, subject, newScore, term});
            return true;
        }
        return false;
    }
}