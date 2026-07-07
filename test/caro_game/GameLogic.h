#pragma once
#include <vector>
#include <cstring>

static const int BOARD_SIZE = 15;
static const int EMPTY = 0;
static const int BLACK = 1;   // Người chơi 1 / Quân Đen
static const int WHITE = 2;   // Người chơi 2 / Bot / Quân Trắng
static const int WIN_LEN  = 5;

struct Move { int r, c; };

struct WinInfo {
    bool found;
    int  r1, c1, r2, c2;   // hai đầu của chuỗi 5 quân thắng
};

class GameLogic {
public:
    int  board[BOARD_SIZE][BOARD_SIZE];
    int  currentPlayer;
    bool gameOver;
    int  winner;        // 0=chưa xong  1=BLACK  2=WHITE  3=hoà
    WinInfo winInfo;
    int  scoreBlack;
    int  scoreWhite;
    std::vector<Move> history;

    GameLogic();
    void reset();
    bool isValid(int r, int c) const;
    bool place(int r, int c);
    bool undo();
    bool full() const;
    int  opp(int p) const { return p == BLACK ? WHITE : BLACK; }

    // Trả về ô cuối cùng được đặt (hoặc {-1,-1} nếu chưa có)
    Move lastMove() const {
        if (history.empty()) return {-1, -1};
        return history.back();
    }

private:
    bool checkWin(int r, int c, int p);
};
