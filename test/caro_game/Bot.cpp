#include "Bot.h"
#include <algorithm>
#include <random>
using namespace std;

Bot::Bot(int p, Difficulty d) : botPlayer(p), diff(d) {}

int Bot::searchDepth() const {
    switch (diff) {
        case Difficulty::EASY:   return 1;
        case Difficulty::MEDIUM: return 3;
        case Difficulty::HARD:   return 5;
    }
    return 3;
}

// Lấy các ô trống trong phạm vi 'range' quanh quân đã đặt
vector<Move> Bot::candidates(const GameLogic& g) const {
    const int RANGE = 2;
    bool visited[BOARD_SIZE][BOARD_SIZE] = {};
    vector<Move> result;

    bool anyStone = false;
    for (int r = 0; r < BOARD_SIZE && !anyStone; r++)
        for (int c = 0; c < BOARD_SIZE && !anyStone; c++)
            if (g.board[r][c] != EMPTY) anyStone = true;

    // Bàn cờ trống → đánh giữa
    if (!anyStone) return {{BOARD_SIZE/2, BOARD_SIZE/2}};

    for (int r = 0; r < BOARD_SIZE; r++)
        for (int c = 0; c < BOARD_SIZE; c++) {
            if (g.board[r][c] == EMPTY) continue;
            for (int dr = -RANGE; dr <= RANGE; dr++)
                for (int dc = -RANGE; dc <= RANGE; dc++) {
                    int nr = r+dr, nc = c+dc;
                    if (nr>=0 && nr<BOARD_SIZE && nc>=0 && nc<BOARD_SIZE
                        && g.board[nr][nc]==EMPTY && !visited[nr][nc]) {
                        visited[nr][nc] = true;
                        result.push_back({nr, nc});
                    }
                }
        }
    return result;
}

// Điểm cho 1 đoạn liên tiếp (cnt quân, open đầu mở)
// isBot=true → điểm dương (lợi cho bot); isBot=false → hệ số nhân cao hơn (phòng thủ ưu tiên)
int Bot::segScore(int cnt, int open, bool isBot) const {
    int s = 0;
    if      (cnt >= 5)             s = WIN_VAL;
    else if (cnt == 4 && open==2)  s = 80000;   // "tứ sống" = gần như thắng
    else if (cnt == 4 && open==1)  s = 10000;   // "tứ chết"
    else if (cnt == 3 && open==2)  s = 3000;    // "tam sống"
    else if (cnt == 3 && open==1)  s = 300;
    else if (cnt == 2 && open==2)  s = 100;
    else if (cnt == 2 && open==1)  s = 15;
    else if (cnt == 1 && open==2)  s = 5;

    // Bot phòng thủ nhẹ hơn tấn công → nhân 1.3 cho nguy cơ đối thủ
    return isBot ? s : s * 13 / 10;
}

int Bot::evaluate(const GameLogic& g) const {
    if (g.gameOver) {
        if (g.winner == botPlayer)        return  WIN_VAL * 10;
        if (g.winner == g.opp(botPlayer)) return -WIN_VAL * 10;
        return 0;
    }

    static const int DR[] = {0, 1, 1,  1};
    static const int DC[] = {1, 0, 1, -1};
    int total = 0;

    for (int r = 0; r < BOARD_SIZE; r++)
        for (int c = 0; c < BOARD_SIZE; c++) {
            if (g.board[r][c] == EMPTY) continue;
            int p     = g.board[r][c];
            bool isBot = (p == botPlayer);

            for (int d = 0; d < 4; d++) {
                // Chỉ tính từ "đầu" của đoạn (tránh đếm trùng)
                int pr = r - DR[d], pc = c - DC[d];
                if (pr>=0 && pr<BOARD_SIZE && pc>=0 && pc<BOARD_SIZE && g.board[pr][pc]==p)
                    continue;

                // Đếm chiều dài đoạn
                int cnt = 0, nr = r, nc = c;
                while (nr>=0 && nr<BOARD_SIZE && nc>=0 && nc<BOARD_SIZE && g.board[nr][nc]==p) {
                    cnt++; nr += DR[d]; nc += DC[d];
                }

                // Đầu sau
                int open = 0;
                if (pr>=0 && pr<BOARD_SIZE && pc>=0 && pc<BOARD_SIZE && g.board[pr][pc]==EMPTY) open++;
                if (nr>=0 && nr<BOARD_SIZE && nc>=0 && nc<BOARD_SIZE && g.board[nr][nc]==EMPTY) open++;

                int s = segScore(cnt, open, isBot);
                total += isBot ? s : -s;
            }
        }
    return total;
}

int Bot::minimax(GameLogic& g, int depth, int alpha, int beta, bool maxing) {
    if (g.gameOver || depth == 0) return evaluate(g);

    auto moves = candidates(g);
    if (moves.empty()) return evaluate(g);

    if (maxing) {
        int best = -INF;
        for (auto& m : moves) {
            g.place(m.r, m.c);
            best  = max(best, minimax(g, depth-1, alpha, beta, false));
            g.undo();
            alpha = max(alpha, best);
            if (alpha >= beta) break;
        }
        return best;
    } else {
        int best = INF;
        for (auto& m : moves) {
            g.place(m.r, m.c);
            best = min(best, minimax(g, depth-1, alpha, beta, true));
            g.undo();
            beta = min(beta, best);
            if (alpha >= beta) break;
        }
        return best;
    }
}

Move Bot::getBestMove(GameLogic& g) {
    auto moves = candidates(g);
    if (moves.empty()) return {BOARD_SIZE/2, BOARD_SIZE/2};
    if (moves.size() == 1) return moves[0];

    int maxDepth = searchDepth();

    // Easy: thêm nhiễu ngẫu nhiên
    if (diff == Difficulty::EASY) {
        static mt19937 rng(12345);
        if (uniform_int_distribution<>(0, 9)(rng) < 3) {
            shuffle(moves.begin(), moves.end(), rng);
            return moves[0];
        }
    }

    Move best = moves[0];
    int  bestScore = -INF;

    for (auto& m : moves) {
        g.place(m.r, m.c);
        int score;
        if (g.gameOver) {
            score = (g.winner == botPlayer) ? INF : -INF;
        } else {
            score = minimax(g, maxDepth - 1, -INF, INF, false);
        }
        g.undo();

        if (score > bestScore) {
            bestScore = score;
            best      = m;
        }
    }
    return best;
}
