#include "ScoreService.h"
#include <iostream>

namespace ScoreService {
    void updateScore(Score& sc, double newScore) {
        sc.value = newScore;
    }

    void updateScore(std::vector<Score>& scores, int index, double newScore) {
        if (index >= 0 && index < static_cast<int>(scores.size())) {
            scores[index].value = newScore;
        } else {
            std::cout << "下标越界！\n";
        }
    }

    bool updateScore(std::vector<Score>& scores, const std::string& studentId, const std::string& subject, double newScore) {
        for (auto& s : scores) {
            if (s.studentId == studentId && s.subject == subject) {
                s.value = newScore;
                return true;
            }
        }
        return false;
    }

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