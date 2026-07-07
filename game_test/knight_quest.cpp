// Knight's Quest - Hiệp sĩ qua ải gặp công chúa
// Controls: A/D hoặc ←/→ để di chuyển, W/↑ để nhảy, SPACE để bắn, Q thoát

#include <ncurses.h>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <cmath>
#include <algorithm>
#include <string>
#include <unistd.h>
#include <sstream>

// ============================================================
// Constants
// ============================================================
static const int SW        = 80;   // Screen width
static const int SH        = 24;   // Screen height
static const int FLOOR_Y   = 19;   // Y tọa độ sàn (player đứng ở đây)
static const float GRAVITY     = 0.38f;
static const float JUMP_VEL    = -3.2f;
static const float PLAYER_SPD  = 1.3f;
static const float BULLET_SPD  = 2.8f;
static const float SKEL_CHASE  = 0.55f;
static const float SKEL_PATROL = 0.30f;
static const int   SHOOT_CD    = 18;
static const int   INVINC_T    = 70;
static const int   DETECT_R    = 20;   // Tầm phát hiện của skeleton

// Color pairs
enum {
    CP_PLAYER   = 1,
    CP_SKEL     = 2,
    CP_FIRE     = 3,
    CP_BULLET   = 4,
    CP_PRINCESS = 5,
    CP_UI       = 6,
    CP_GROUND   = 7,
    CP_BORDER   = 8,
    CP_HURT     = 9,
    CP_FIREWALL = 10
};

// ============================================================
// Data structures
// ============================================================

struct Bullet {
    float x, y;
    int   dir;
    bool  alive;
};

struct Skeleton {
    float x, y, vy;
    int   hp, maxHp;
    int   dir;
    int   attackCD, patrolTimer, patrolDir, invincTimer;
    bool  alive, onGround, aggro;
};

struct FirePillar {
    int x, height, anim;
};

struct Player {
    float x, y, vy;
    int   hp, maxHp;
    int   dir, shootCD, invincTimer, shootAnim;
    bool  onGround;
};

struct StageData {
    int   worldW;
    int   princessX;
    std::vector<int>                  skelPositions;
    std::vector<std::pair<int,int>>   pillarData;    // {x, height}
    float wallSpeed;
    float wallStartX;
    int   skelHP;
};

// ============================================================
// Stage definitions - 3 màn chơi
// ============================================================
static const std::vector<StageData> STAGES = {
    // Stage 1 – Nhập môn
    {
        150, 145,
        {30, 55, 80, 105, 130, 143},
        {{18,3},{42,4},{65,3},{88,4},{112,3},{135,5}},
        0.13f, -35.0f, 3
    },
    // Stage 2 – Thách thức
    {
        200, 195,
        {22, 42, 62, 82, 102, 125, 148, 168, 185, 193},
        {{14,4},{35,5},{58,4},{80,5},{103,3},{126,5},{148,4},{170,6},{188,4}},
        0.20f, -40.0f, 5
    },
    // Stage 3 – Trận cuối
    {
        250, 245,
        {18, 34, 50, 66, 82, 98, 114, 132, 150, 168, 186, 204, 222, 238},
        {{12,4},{28,6},{48,5},{68,6},{88,4},{108,7},{128,5},{148,6},{168,5},{188,6},{210,5},{228,6}},
        0.28f, -45.0f, 7
    }
};

// ============================================================
// Global game state
// ============================================================
static Player               gPlayer;
static std::vector<Skeleton> gSkels;
static std::vector<Bullet>   gBullets;
static std::vector<FirePillar> gPillars;
static float  gFireWallX   = -40.0f;
static float  gFireWallSpd = 0.13f;
static int    gCameraX     = 0;
static int    gWorldW      = 0;
static int    gPrincessX   = 0;
static int    gStageIdx    = 0;
static int    gScore       = 0;
static bool   gGameOver    = false;
static bool   gVictory     = false;
static bool   gStageCleared = false;
static int    gStageClearTimer = 0;

// ============================================================
// Helpers
// ============================================================
static int wx2sx(float wx) { return (int)wx - gCameraX; }

static void updateCamera() {
    int target = (int)gPlayer.x - SW / 3;
    target = std::max(0, std::min(target, gWorldW - SW));
    gCameraX = target;
}

// ============================================================
// Init / Reset
// ============================================================
static void initStage(int idx) {
    const StageData& s = STAGES[idx];
    gWorldW   = s.worldW;
    gPrincessX = s.princessX;

    gPlayer.x          = 3.0f;
    gPlayer.y          = (float)FLOOR_Y;
    gPlayer.vy         = 0.0f;
    gPlayer.onGround   = true;
    gPlayer.dir        = 1;
    gPlayer.shootCD    = 0;
    gPlayer.invincTimer= 0;
    gPlayer.shootAnim  = 0;
    // HP carry-over giữa các màn (không hồi máu tự động)

    gSkels.clear();
    for (int sx : s.skelPositions) {
        Skeleton sk = {};
        sk.x         = (float)sx;
        sk.y         = (float)FLOOR_Y;
        sk.hp        = s.skelHP;
        sk.maxHp     = s.skelHP;
        sk.alive     = true;
        sk.onGround  = true;
        sk.dir       = -1;
        sk.patrolDir = (rand() % 2) ? 1 : -1;
        sk.patrolTimer = 30 + rand() % 60;
        gSkels.push_back(sk);
    }

    gPillars.clear();
    for (auto& pd : s.pillarData) {
        gPillars.push_back({pd.first, pd.second, 0});
    }

    gBullets.clear();
    gFireWallX   = s.wallStartX;
    gFireWallSpd = s.wallSpeed;
    gCameraX     = 0;
    gStageCleared = false;
}

static void startGame() {
    gStageIdx   = 0;
    gScore      = 0;
    gGameOver   = false;
    gVictory    = false;
    gPlayer.maxHp = 5;
    gPlayer.hp    = 5;
    initStage(0);
}

// ============================================================
// Update logic
// ============================================================
static void update(int ch) {
    if (gGameOver || gVictory) return;

    // Chờ giữa các màn
    if (gStageCleared) {
        gStageClearTimer--;
        if (gStageClearTimer <= 0) {
            gStageCleared = false;
            gStageIdx++;
            if (gStageIdx >= (int)STAGES.size()) {
                gVictory = true;
            } else {
                initStage(gStageIdx);
            }
        }
        return;
    }

    // --- Input xử lý ---
    if (ch == KEY_LEFT  || ch == 'a' || ch == 'A') { gPlayer.x -= PLAYER_SPD; gPlayer.dir = -1; }
    if (ch == KEY_RIGHT || ch == 'd' || ch == 'D') { gPlayer.x += PLAYER_SPD; gPlayer.dir =  1; }
    if ((ch == KEY_UP   || ch == 'w' || ch == 'W') && gPlayer.onGround) {
        gPlayer.vy       = JUMP_VEL;
        gPlayer.onGround = false;
    }
    if (ch == ' ' && gPlayer.shootCD <= 0) {
        Bullet b;
        b.x    = gPlayer.x + gPlayer.dir * 1.2f;
        b.y    = gPlayer.y - 1.0f;   // chiều cao súng
        b.dir  = gPlayer.dir;
        b.alive = true;
        gBullets.push_back(b);
        gPlayer.shootCD  = SHOOT_CD;
        gPlayer.shootAnim = 8;
    }

    // Giới hạn player trong world
    float leftBound = std::max(0.0f, gFireWallX + 1.5f);
    gPlayer.x = std::max(leftBound, std::min(gPlayer.x, (float)(gWorldW - 1)));

    // --- Trọng lực player ---
    gPlayer.vy += GRAVITY;
    gPlayer.y  += gPlayer.vy;
    if (gPlayer.y >= FLOOR_Y) {
        gPlayer.y        = (float)FLOOR_Y;
        gPlayer.vy       = 0.0f;
        gPlayer.onGround = true;
    }

    // Cooldown timers
    if (gPlayer.shootCD   > 0) gPlayer.shootCD--;
    if (gPlayer.shootAnim > 0) gPlayer.shootAnim--;
    if (gPlayer.invincTimer > 0) gPlayer.invincTimer--;

    // --- Fire wall catch player → Game Over ---
    if (gPlayer.x <= gFireWallX + 0.5f && gFireWallX >= 0) {
        gGameOver = true;
        return;
    }

    // --- Fire pillar damage ---
    if (gPlayer.invincTimer <= 0) {
        for (auto& p : gPillars) {
            if (std::abs((int)gPlayer.x - p.x) <= 0 && gPlayer.y >= FLOOR_Y - p.height) {
                gPlayer.hp--;
                gPlayer.invincTimer = INVINC_T;
                gScore = std::max(0, gScore - 50);
                if (gPlayer.hp <= 0) { gGameOver = true; return; }
                break;
            }
        }
    }

    // --- Fire wall advance ---
    gFireWallX += gFireWallSpd;

    // --- Update bullets ---
    for (auto& b : gBullets) {
        if (!b.alive) continue;
        b.x += BULLET_SPD * b.dir;

        // Ra khỏi world
        if (b.x < 0 || b.x >= gWorldW) { b.alive = false; continue; }

        // Trúng fire pillar → đạn biến mất
        for (auto& p : gPillars) {
            if (std::abs((int)b.x - p.x) <= 0 && b.y >= FLOOR_Y - p.height) {
                b.alive = false; break;
            }
        }
        if (!b.alive) continue;

        // Trúng skeleton
        for (auto& sk : gSkels) {
            if (!sk.alive || sk.invincTimer > 0) continue;
            if (std::abs(b.x - sk.x) < 1.2f && std::abs(b.y - sk.y) < 1.5f) {
                sk.hp--;
                sk.invincTimer = 22;
                b.alive = false;
                gScore += 10;
                if (sk.hp <= 0) {
                    sk.alive = false;
                    gScore += 100 * (gStageIdx + 1);
                }
                break;
            }
        }
    }
    gBullets.erase(
        std::remove_if(gBullets.begin(), gBullets.end(), [](const Bullet& b){ return !b.alive; }),
        gBullets.end());

    // --- Update skeletons ---
    for (auto& sk : gSkels) {
        if (!sk.alive) continue;

        float dx   = gPlayer.x - sk.x;
        float dist = std::abs(dx);

        // Aggro logic
        if (dist < DETECT_R)          sk.aggro = true;
        else if (dist > DETECT_R * 2.5f) sk.aggro = false;

        if (sk.aggro) {
            sk.dir = (dx > 0) ? 1 : -1;
            sk.x  += SKEL_CHASE * sk.dir;
        } else {
            if (--sk.patrolTimer <= 0) {
                sk.patrolDir   = -sk.patrolDir;
                sk.patrolTimer = 25 + rand() % 60;
            }
            sk.x   += SKEL_PATROL * sk.patrolDir;
            sk.dir  = sk.patrolDir;
        }

        sk.x = std::max(1.0f, std::min(sk.x, (float)(gWorldW - 2)));
        sk.y = (float)FLOOR_Y;

        // Đánh cận chiến bằng dao
        if (dist < 1.8f && sk.attackCD <= 0 && gPlayer.invincTimer <= 0) {
            gPlayer.hp--;
            gPlayer.invincTimer = INVINC_T;
            sk.attackCD = 45;
            gScore = std::max(0, gScore - 25);
            if (gPlayer.hp <= 0) { gGameOver = true; return; }
        }
        if (sk.attackCD   > 0) sk.attackCD--;
        if (sk.invincTimer > 0) sk.invincTimer--;
    }

    // --- Animate fire pillars ---
    for (auto& p : gPillars) p.anim = (p.anim + 1) % 8;

    // --- Check stage clear: chạm tới công chúa ---
    if ((int)gPlayer.x >= gPrincessX - 1) {
        gStageCleared     = true;
        gStageClearTimer  = 160;
        int bonus = 500 * (gStageIdx + 1);
        gScore += bonus;
        // Thưởng máu khi qua màn
        gPlayer.hp = std::min(gPlayer.maxHp, gPlayer.hp + 1);
    }

    updateCamera();
}

// ============================================================
// Render
// ============================================================
static void render() {
    erase();

    // ── Header bar ──────────────────────────────────────────
    attron(COLOR_PAIR(CP_UI) | A_BOLD);
    mvprintw(0, 0, " KNIGHT'S QUEST  Màn:%d/3  Điểm:%05d  HP:", gStageIdx+1, gScore);
    attroff(COLOR_PAIR(CP_UI) | A_BOLD);

    // HP bar
    for (int i = 0; i < gPlayer.maxHp; i++) {
        if (i < gPlayer.hp) {
            attron(COLOR_PAIR(CP_FIRE) | A_BOLD);
            addstr("\xe2\x99\xa5"); // ♥ UTF-8, fallback to diamond
        } else {
            attron(COLOR_PAIR(CP_BORDER));
            addch('.');
            attroff(COLOR_PAIR(CP_BORDER));
        }
        attroff(COLOR_PAIR(CP_FIRE) | A_BOLD);
    }
    // Stage danger indicator
    attron(COLOR_PAIR(CP_FIRE));
    if (gFireWallX > gCameraX - 10 && gFireWallX < gCameraX + SW) {
        int dist = (int)(gPlayer.x - gFireWallX);
        mvprintw(0, 68, " FIRE!+%d ", dist);
    }
    attroff(COLOR_PAIR(CP_FIRE));

    // ── Separator ───────────────────────────────────────────
    attron(COLOR_PAIR(CP_BORDER));
    mvhline(1, 0, ACS_HLINE, SW);
    mvhline(SH-3, 0, ACS_HLINE, SW);
    attroff(COLOR_PAIR(CP_BORDER));

    // ── Ground ──────────────────────────────────────────────
    attron(COLOR_PAIR(CP_GROUND));
    for (int sx = 0; sx < SW; sx++) {
        int wx = sx + gCameraX;
        if (wx >= 0 && wx < gWorldW) {
            mvaddch(FLOOR_Y + 1, sx, ACS_CKBOARD);
        }
    }
    attroff(COLOR_PAIR(CP_GROUND));

    // ── Fire wall (tường lửa từ trái) ───────────────────────
    {
        int fwSX = (int)gFireWallX - gCameraX;
        if (fwSX < SW) {
            for (int row = 2; row <= FLOOR_Y + 1; row++) {
                int rightEdge = std::min(fwSX, SW - 1);
                for (int sx = 0; sx <= rightEdge && sx < SW; sx++) {
                    attron(COLOR_PAIR(CP_FIREWALL) | A_BOLD);
                    // Hiệu ứng lửa động
                    char fc;
                    int rv = (row + sx + (int)(gFireWallX * 3)) % 5;
                    if      (rv == 0) fc = '|';
                    else if (rv == 1) fc = '}';
                    else if (rv == 2) fc = '{';
                    else if (rv == 3) fc = '!';
                    else              fc = '*';
                    mvaddch(row, sx, fc);
                    attroff(COLOR_PAIR(CP_FIREWALL) | A_BOLD);
                }
            }
        }
    }

    // ── Fire pillars (cột lửa cản đường) ────────────────────
    static const char FIRE_CHR[] = "|!}{*!|!";
    for (auto& p : gPillars) {
        int sx = wx2sx(p.x);
        if (sx < 0 || sx >= SW) continue;
        attron(COLOR_PAIR(CP_FIRE) | A_BOLD);
        for (int i = 0; i < p.height; i++) {
            int ry = FLOOR_Y - i;
            if (ry >= 2) {
                char fc = FIRE_CHR[(p.anim + i) % 8];
                mvaddch(ry, sx, fc);
            }
        }
        // Đầu lửa sáng hơn
        if (FLOOR_Y - p.height >= 2) {
            attron(A_BLINK);
            mvaddch(FLOOR_Y - p.height, sx, '^');
            attroff(A_BLINK);
        }
        attroff(COLOR_PAIR(CP_FIRE) | A_BOLD);
    }

    // ── Princess (công chúa) ─────────────────────────────────
    {
        int sx = wx2sx(gPrincessX);
        if (sx >= 2 && sx < SW - 2) {
            attron(COLOR_PAIR(CP_PRINCESS) | A_BOLD);
            mvprintw(FLOOR_Y - 3, sx - 1, "\\Q/");  // Crown + arms
            mvprintw(FLOOR_Y - 2, sx,     "@");      // Head
            mvprintw(FLOOR_Y - 1, sx - 1, "(_)");   // Dress
            attroff(COLOR_PAIR(CP_PRINCESS) | A_BOLD);
        }
    }

    // ── Skeletons (bộ xương dùng dao) ──────────────────────
    for (auto& sk : gSkels) {
        if (!sk.alive) continue;
        int sx = wx2sx((int)sk.x);
        if (sx < 0 || sx >= SW) continue;

        bool flash = (sk.invincTimer > 0) && (sk.invincTimer % 4 < 2);
        int  col   = flash ? CP_HURT : CP_SKEL;

        attron(COLOR_PAIR(col) | A_BOLD);
        // Skull head + body with knife
        mvaddch(FLOOR_Y - 2, sx, 'Y');  // skull
        if (sk.aggro) {
            // Đang tấn công - giơ dao
            if (sk.dir == 1)
                mvprintw(FLOOR_Y - 1, sx - 1, ">S>");
            else
                mvprintw(FLOOR_Y - 1, sx - 1, "<S<");
        } else {
            mvprintw(FLOOR_Y - 1, sx, "S");
        }

        // HP bar mini cho skeleton
        if (sk.hp < sk.maxHp && sx + 1 < SW && sx - 1 >= 0) {
            attron(COLOR_PAIR(CP_HURT));
            for (int h = 0; h < sk.maxHp; h++) {
                mvaddch(FLOOR_Y - 3, sx - sk.maxHp/2 + h,
                        h < sk.hp ? '#' : '.');
            }
            attroff(COLOR_PAIR(CP_HURT));
        }
        attroff(COLOR_PAIR(col) | A_BOLD);
    }

    // ── Bullets (đạn) ───────────────────────────────────────
    for (auto& b : gBullets) {
        int sx = wx2sx((int)b.x);
        int sy = (int)b.y;
        if (sx < 0 || sx >= SW || sy < 2 || sy > FLOOR_Y) continue;
        attron(COLOR_PAIR(CP_BULLET) | A_BOLD);
        mvaddch(sy, sx, b.dir > 0 ? '>' : '<');
        attroff(COLOR_PAIR(CP_BULLET) | A_BOLD);
    }

    // ── Player (hiệp sĩ) ─────────────────────────────────────
    {
        int sx = wx2sx((int)gPlayer.x);
        int sy = (int)gPlayer.y;

        bool blink = (gPlayer.invincTimer > 0) && (gPlayer.invincTimer % 6 < 3);
        if (!blink && sx >= 0 && sx < SW) {
            attron(COLOR_PAIR(CP_PLAYER) | A_BOLD);

            // Mũ giáp
            mvaddch(sy - 2, sx, 'n');

            // Thân + súng
            if (gPlayer.shootAnim > 0) {
                if (gPlayer.dir == 1) {
                    if (sx + 1 < SW) mvprintw(sy - 1, sx, "K=");
                } else {
                    if (sx - 1 >= 0) mvprintw(sy - 1, sx - 1, "=K");
                }
            } else {
                mvaddch(sy - 1, sx, 'K');
            }
            attroff(COLOR_PAIR(CP_PLAYER) | A_BOLD);
        }
    }

    // ── Controls hint ────────────────────────────────────────
    attron(COLOR_PAIR(CP_UI));
    mvprintw(SH-2, 0, " A/D:Di chuyen  W:Nhay  SPACE:Ban  Q:Thoat  R:Choi lai");
    attroff(COLOR_PAIR(CP_UI));

    // ── Progress bar ─────────────────────────────────────────
    {
        attron(COLOR_PAIR(CP_BORDER));
        mvaddch(SH-1, 0, '[');
        mvaddch(SH-1, SW-1, ']');
        attroff(COLOR_PAIR(CP_BORDER));

        int barW = SW - 2;
        int pProg = (int)((gPlayer.x    / gWorldW) * barW);
        int fProg = (int)((std::max(0.0f, gFireWallX) / gWorldW) * barW);
        int eProg = (int)(((float)gPrincessX / gWorldW) * barW);
        pProg = std::max(0, std::min(pProg, barW-1));
        fProg = std::max(0, std::min(fProg, barW-1));
        eProg = std::max(0, std::min(eProg, barW-1));

        for (int i = 0; i < barW; i++) {
            int bx = 1 + i;
            if (i == eProg) {
                attron(COLOR_PAIR(CP_PRINCESS) | A_BOLD);
                mvaddch(SH-1, bx, 'P');
                attroff(COLOR_PAIR(CP_PRINCESS) | A_BOLD);
            } else if (i == pProg) {
                attron(COLOR_PAIR(CP_PLAYER) | A_BOLD);
                mvaddch(SH-1, bx, 'K');
                attroff(COLOR_PAIR(CP_PLAYER) | A_BOLD);
            } else if (i <= fProg) {
                attron(COLOR_PAIR(CP_FIREWALL));
                mvaddch(SH-1, bx, '#');
                attroff(COLOR_PAIR(CP_FIREWALL));
            } else {
                attron(COLOR_PAIR(CP_UI));
                mvaddch(SH-1, bx, '-');
                attroff(COLOR_PAIR(CP_UI));
            }
        }
    }

    // ── Overlays ─────────────────────────────────────────────

    // Stage cleared
    if (gStageCleared) {
        int mx = SW/2 - 12;
        attron(COLOR_PAIR(CP_PRINCESS) | A_BOLD);
        mvprintw(SH/2 - 2, mx + 4, "=== MAN %d HOAN THANH! ===", gStageIdx+1);
        mvprintw(SH/2,     mx + 3, "+%d diem thuong!", 500*(gStageIdx+1));
        mvprintw(SH/2 + 2, mx + 2, "+1 mau hoi phuc!");
        attroff(COLOR_PAIR(CP_PRINCESS) | A_BOLD);
    }

    // Game over
    if (gGameOver) {
        // Dark box
        attron(COLOR_PAIR(CP_HURT) | A_BOLD);
        int mx = SW/2 - 14;
        mvprintw(SH/2 - 3, mx + 6,  "╔══════════════════╗");
        mvprintw(SH/2 - 2, mx + 6,  "║   THUA ROI! :(   ║");
        mvprintw(SH/2 - 1, mx + 6,  "╚══════════════════╝");
        mvprintw(SH/2 + 1, mx + 4,  "Diem cuoi: %d", gScore);
        mvprintw(SH/2 + 3, mx + 2,  "[R] Choi lai   [Q] Thoat");
        attroff(COLOR_PAIR(CP_HURT) | A_BOLD);
    }

    // Victory
    if (gVictory) {
        attron(COLOR_PAIR(CP_PRINCESS) | A_BOLD);
        int mx = SW/2 - 16;
        mvprintw(SH/2 - 4, mx + 6,  "╔══════════════════════╗");
        mvprintw(SH/2 - 3, mx + 6,  "║  CHUC MUNG CHIEN SI! ║");
        mvprintw(SH/2 - 2, mx + 6,  "╚══════════════════════╝");
        mvprintw(SH/2,     mx + 2,  "Hieu si da gap duoc cong chua!");
        mvprintw(SH/2 + 1, mx + 4,  "Ho song hanh phuc mai mai~ <3");
        mvprintw(SH/2 + 3, mx + 5,  "DIEM CUOI: %d", gScore);
        mvprintw(SH/2 + 5, mx + 2,  "[R] Choi lai   [Q] Thoat");
        attroff(COLOR_PAIR(CP_PRINCESS) | A_BOLD);
    }

    refresh();
}

// ============================================================
// Title screen
// ============================================================
static void showTitle() {
    erase();
    attron(COLOR_PAIR(CP_PLAYER) | A_BOLD);
    mvprintw(3,  SW/2-14, "  _  _  _  _  ___  _  _ ___  ___ ");
    mvprintw(4,  SW/2-14, " | || \\| ||_ |_ _|| || |'_ _'/ __'");
    mvprintw(5,  SW/2-14, " | || .` |  _|| |  | || | | | \\__ \\");
    mvprintw(6,  SW/2-14, " |_||_|\\_||_| |_|  |__/ |_|  \\___/");
    mvprintw(7,  SW/2-14, "      Q U E S T  -  Hanh Trinh Ai");
    attroff(COLOR_PAIR(CP_PLAYER) | A_BOLD);

    attron(COLOR_PAIR(CP_UI));
    mvprintw(9,  SW/2-18, "Mot hieu si dung sung de vuot qua 3 ai toi gap cong chua.");
    mvprintw(10, SW/2-16, "Bo xuong dung dao can duong, cot lua thuc day tien len!");
    attroff(COLOR_PAIR(CP_UI));

    attron(COLOR_PAIR(CP_SKEL) | A_BOLD);
    mvprintw(12, SW/2-12, "Nhan vat:  K = Hieu si (ban)");
    mvprintw(13, SW/2-12, "           S = Bo xuong (ke dich)");
    attron(COLOR_PAIR(CP_FIRE));
    mvprintw(14, SW/2-12, "           | = Cot lua (can tho)");
    mvprintw(15, SW/2-12, "          ## = Tuong lua (tien len!)");
    attroff(COLOR_PAIR(CP_FIRE));
    attroff(COLOR_PAIR(CP_SKEL) | A_BOLD);

    attron(COLOR_PAIR(CP_BORDER));
    mvprintw(17, SW/2-12, "Dieu khien:");
    mvprintw(18, SW/2-12, "  A / <- : Di trai    D / -> : Di phai");
    mvprintw(19, SW/2-12, "  W / ^  : Nhay        SPACE  : Ban");
    mvprintw(20, SW/2-12, "  Q      : Thoat        R     : Choi lai");
    attroff(COLOR_PAIR(CP_BORDER));

    attron(COLOR_PAIR(CP_PRINCESS) | A_BOLD | A_BLINK);
    mvprintw(22, SW/2-10, ">>> Nhan ENTER de bat dau! <<<");
    attroff(COLOR_PAIR(CP_PRINCESS) | A_BOLD | A_BLINK);

    refresh();
    nodelay(stdscr, FALSE);  // Blocking input on title
    while (true) {
        int c = getch();
        if (c == '\n' || c == '\r' || c == ' ' || c == KEY_ENTER) break;
        if (c == 'q' || c == 'Q') { endwin(); exit(0); }
    }
    nodelay(stdscr, TRUE);
}

// ============================================================
// main
// ============================================================
int main() {
    srand((unsigned)time(nullptr));

    initscr();
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    nodelay(stdscr, TRUE);
    curs_set(0);

    if (has_colors()) {
        start_color();
        use_default_colors();
        init_pair(CP_PLAYER,   COLOR_YELLOW,  COLOR_BLACK);
        init_pair(CP_SKEL,     COLOR_WHITE,   COLOR_BLACK);
        init_pair(CP_FIRE,     COLOR_RED,     COLOR_BLACK);
        init_pair(CP_BULLET,   COLOR_CYAN,    COLOR_BLACK);
        init_pair(CP_PRINCESS, COLOR_MAGENTA, COLOR_BLACK);
        init_pair(CP_UI,       COLOR_GREEN,   COLOR_BLACK);
        init_pair(CP_GROUND,   COLOR_GREEN,   COLOR_BLACK);
        init_pair(CP_BORDER,   COLOR_WHITE,   COLOR_BLACK);
        init_pair(CP_HURT,     COLOR_RED,     COLOR_BLACK);
        init_pair(CP_FIREWALL, COLOR_RED,     COLOR_BLACK);
    }

    showTitle();
    startGame();

    // Game loop ~30 FPS
    while (true) {
        int ch = getch();

        if (ch == 'q' || ch == 'Q') break;

        if ((gGameOver || gVictory) && (ch == 'r' || ch == 'R')) {
            startGame();
        }

        update(ch);
        render();

        usleep(33333);  // ~30 FPS
    }

    endwin();
    return 0;
}
