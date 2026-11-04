#pragma once
#include <vector>
#include <string>
#include "Score.h"

namespace ScoreService {
    void updateScore(Score& sc, double newScore);
    void updateScore(std::vector<Score>& scores, int index, double newScore);
    bool updateScore(std::vector<Score>& scores, const std::string& studentId,
         const std::string& subject, double newScore);
    bool updateScore(std::vector<Score>& scores, const std::string& studentId,
         const std::string& subject, double newScore, 
         const std::string& term, bool createIfMissing);
}