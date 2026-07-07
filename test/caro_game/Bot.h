#pragma once
#include "GameLogic.h"
#include <climits>
#include <vector>

enum class Difficulty { EASY, MEDIUM, HARD };

class Bot {
public:
    int        botPlayer;
    Difficulty diff;

    Bot(int player = WHITE, Difficulty d = Difficulty::MEDIUM);

    // Trả về nước đi tốt nhất cho bot
    Move getBestMove(GameLogic& g);

private:
    static const int INF     = 10000000;
    static const int WIN_VAL = 1000000;

    int  searchDepth()  const;
    std::vector<Move> candidates(const GameLogic& g) const;
    int  evaluate(const GameLogic& g) const;
    int  segScore(int cnt, int open, bool isBot) const;
    int  minimax(GameLogic& g, int depth, int alpha, int beta, bool maxing);
};
