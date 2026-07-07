#include "GameLogic.h"
#include <algorithm>
using std::max;

GameLogic::GameLogic() : scoreBlack(0), scoreWhite(0) {
    reset();
}

void GameLogic::reset() {
    memset(board, 0, sizeof board);
    currentPlayer = BLACK;
    gameOver      = false;
    winner        = 0;
    winInfo       = {false, 0, 0, 0, 0};
    history.clear();
}

bool GameLogic::isValid(int r, int c) const {
    return r >= 0 && r < BOARD_SIZE
        && c >= 0 && c < BOARD_SIZE
        && board[r][c] == EMPTY
        && !gameOver;
}

bool GameLogic::place(int r, int c) {
    if (!isValid(r, c)) return false;

    board[r][c] = currentPlayer;
    history.push_back({r, c});

    if (checkWin(r, c, currentPlayer)) {
        gameOver = true;
        winner   = currentPlayer;
        if (winner == BLACK) scoreBlack++;
        else                 scoreWhite++;
    } else if (full()) {
        gameOver = true;
        winner   = 3;   // hoà
    } else {
        currentPlayer = opp(currentPlayer);
    }
    return true;
}

bool GameLogic::undo() {
    if (history.empty()) return false;

    // Hoàn tác kết quả trận
    if (gameOver) {
        if      (winner == BLACK) scoreBlack = max(0, scoreBlack - 1);
        else if (winner == WHITE) scoreWhite = max(0, scoreWhite - 1);
        gameOver    = false;
        winner      = 0;
        winInfo     = {false, 0, 0, 0, 0};
    }

    auto mv = history.back();
    history.pop_back();
    board[mv.r][mv.c] = EMPTY;

    // BLACK đi trước: sau N nước, lượt = BLACK nếu N chẵn
    currentPlayer = (history.size() % 2 == 0) ? BLACK : WHITE;
    return true;
}

bool GameLogic::full() const {
    for (int r = 0; r < BOARD_SIZE; r++)
        for (int c = 0; c < BOARD_SIZE; c++)
            if (board[r][c] == EMPTY) return false;
    return true;
}

bool GameLogic::checkWin(int r, int c, int p) {
    static const int DR[] = {0, 1, 1,  1};
    static const int DC[] = {1, 0, 1, -1};

    for (int d = 0; d < 4; d++) {
        int cnt = 1;
        int r1 = r, c1 = c;
        int r2 = r, c2 = c;

        // Đếm tiến
        for (int s = 1; ; s++) {
            int nr = r + DR[d]*s, nc = c + DC[d]*s;
            if (nr < 0 || nr >= BOARD_SIZE || nc < 0 || nc >= BOARD_SIZE || board[nr][nc] != p) break;
            cnt++; r2 = nr; c2 = nc;
        }
        // Đếm lùi
        for (int s = 1; ; s++) {
            int nr = r - DR[d]*s, nc = c - DC[d]*s;
            if (nr < 0 || nr >= BOARD_SIZE || nc < 0 || nc >= BOARD_SIZE || board[nr][nc] != p) break;
            cnt++; r1 = nr; c1 = nc;
        }

        if (cnt >= WIN_LEN) {
            winInfo = {true, r1, c1, r2, c2};
            return true;
        }
    }
    return false;
}
