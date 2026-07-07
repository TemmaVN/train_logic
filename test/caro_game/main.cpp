/*
 * Co Caro (Gomoku) — SFML 3.x / C++17
 * Ubuntu:  sudo apt install libsfml-dev
 * Build:   make
 * Run:     ./caro
 */

#include <SFML/Graphics.hpp>
#include <string>
#include <vector>
#include <cmath>
#include <algorithm>
#include "GameLogic.h"
#include "Bot.h"

using sf::Color;
using sf::Vector2f;
using sf::FloatRect;

// ─────────────────────────── Layout ──────────────────────────────────────────
static const float CELL     = 40.f;
static const float MARGIN   = 26.f;
static const float PIECE_R  = 16.f;
static const float BOARD_PX = MARGIN*2.f + (BOARD_SIZE-1)*CELL;  // 608
static const float SIDE_W   = 232.f;
static const float SBAR_H   = 36.f;
static const float WIN_W    = BOARD_PX + SIDE_W;
static const float WIN_H    = BOARD_PX + SBAR_H;

// ─────────────────────────── Colors ──────────────────────────────────────────
static const Color C_BOARD  (219,181, 85);
static const Color C_GRID   ( 85, 52, 10);
static const Color C_DOT    ( 70, 40,  5);
static const Color C_BLACK_P( 22, 22, 22);
static const Color C_WHITE_P(248,248,242);
static const Color C_SHADOW (100, 75, 30,140);
static const Color C_WIN    (220, 30, 30);
static const Color C_LAST   (230, 70, 50);
static const Color C_PANEL  (245,242,235);
static const Color C_PBD    (175,162,138);
static const Color C_TXT    ( 35, 28, 18);
static const Color C_TXT2   ( 95, 82, 60);
static const Color C_BTN    ( 98, 76, 40);
static const Color C_BTN_H  (130,105, 55);
static const Color C_BTN_DIS(175,170,162);
static const Color C_BTN_TXT(255,250,235);
static const Color C_RED    (190,  0,  0);
static const Color C_GREEN  ( 30,120, 30);
static const Color C_GH     ( 50,155, 50);
static const Color C_BLUE   ( 40, 62,128);
static const Color C_BLUEH  ( 55, 88,165);
static const Color C_SBAR   ( 48, 38, 22);
static const Color C_SBARTX (230,215,185);

// ─────────────────────────── State ───────────────────────────────────────────
static GameLogic  g_game;
static Bot*       g_bot        = nullptr;
static bool       g_pvp        = false;
static int        g_human      = BLACK;
static Difficulty g_diff       = Difficulty::MEDIUM;
static bool       g_botPend    = false;
static sf::Clock  g_botClock;
static int        g_hoverR = -1, g_hoverC = -1;
static sf::Font   g_font;
static bool       g_fontOK = false;

// ─────────────────────────── Button ──────────────────────────────────────────
enum BtnAct { BTN_NEW, BTN_UNDO, BTN_MODE, BTN_EASY, BTN_MED, BTN_HARD };

struct Btn {
    FloatRect   rc;
    std::string label;
    Color       bg, bgH, tc;
    bool        enabled = true;
    BtnAct      act;

    bool hit(Vector2f mp) const { return enabled && rc.contains(mp); }
};

static std::vector<Btn> g_btns;

// ─────────────────────────── Coord helpers ────────────────────────────────────
static float CX(int c) { return MARGIN + c*CELL; }
static float CY(int r) { return MARGIN + r*CELL; }

static bool HitCell(float x, float y, int& r, int& c) {
    c = (int)((x - MARGIN + CELL*0.5f) / CELL);
    r = (int)((y - MARGIN + CELL*0.5f) / CELL);
    if (c<0||c>=BOARD_SIZE||r<0||r>=BOARD_SIZE) return false;
    float dx=x-CX(c), dy=y-CY(r), lim=CELL*0.5f-3.f;
    return dx*dx+dy*dy < lim*lim;
}

// ─────────────────────────── SFML 3.0 helpers ─────────────────────────────────
// FloatRect: SFML 3.0 dùng {position, size} thay vì {left, top, width, height}
static FloatRect MR(float x, float y, float w, float h) {
    return {{x, y}, {w, h}};
}

// UTF-8 → sf::String
static sf::String S(const std::string& s) {
    return sf::String::fromUtf8(s.begin(), s.end());
}

// ─────────────────────────── Draw primitives ─────────────────────────────────
static void dRect(sf::RenderTarget& rt, FloatRect rc,
                   Color fill, Color bdr = Color::Transparent, float bw = 0.f)
{
    sf::RectangleShape r(rc.size);
    r.setPosition(rc.position);
    r.setFillColor(fill);
    if (bw > 0.f) { r.setOutlineColor(bdr); r.setOutlineThickness(-bw); }
    rt.draw(r);
}

static void dCircle(sf::RenderTarget& rt, float x, float y, float rad,
                     Color fill, Color bdr = Color::Transparent, float bw = 0.f)
{
    sf::CircleShape c(rad);
    c.setOrigin({rad, rad});
    c.setPosition({x, y});
    c.setFillColor(fill);
    if (bw > 0.f) { c.setOutlineColor(bdr); c.setOutlineThickness(-bw); }
    rt.draw(c);
}

static void dThickLine(sf::RenderTarget& rt, Vector2f a, Vector2f b,
                        float thick, Color col)
{
    Vector2f d = b - a;
    float len = std::sqrt(d.x*d.x + d.y*d.y);
    float ang = std::atan2(d.y, d.x) * 180.f / 3.14159265f;
    sf::RectangleShape line({len, thick});
    line.setOrigin({0.f, thick * 0.5f});
    line.setPosition(a);
    line.setRotation(sf::degrees(ang));
    line.setFillColor(col);
    rt.draw(line);
}

static void dText(sf::RenderTarget& rt, const std::string& str,
                   float x, float y, unsigned sz, Color col, bool bold = false)
{
    if (!g_fontOK) return;
    sf::Text t(g_font, S(str), sz);
    t.setFillColor(col);
    if (bold) t.setStyle(sf::Text::Style::Bold);
    t.setPosition({x, y});
    rt.draw(t);
}

static void dTextC(sf::RenderTarget& rt, const std::string& str,
                    FloatRect rc, unsigned sz, Color col, bool bold = false)
{
    if (!g_fontOK) return;
    sf::Text t(g_font, S(str), sz);
    t.setFillColor(col);
    if (bold) t.setStyle(sf::Text::Style::Bold);
    FloatRect b = t.getLocalBounds();
    t.setOrigin({b.position.x + b.size.x * 0.5f,
                 b.position.y + b.size.y * 0.5f});
    t.setPosition({rc.position.x + rc.size.x * 0.5f,
                   rc.position.y + rc.size.y * 0.5f});
    rt.draw(t);
}

static void dBtn(sf::RenderTarget& rt, const Btn& btn, Vector2f mp)
{
    bool hov = btn.enabled && btn.rc.contains(mp);
    Color bg  = !btn.enabled ? C_BTN_DIS : (hov ? btn.bgH : btn.bg);
    Color bdr(std::max(0,(int)bg.r-45),
              std::max(0,(int)bg.g-45),
              std::max(0,(int)bg.b-45));
    dRect(rt, btn.rc, bg, bdr, 1.f);
    dTextC(rt, btn.label, btn.rc, 13,
           btn.enabled ? btn.tc : Color(200,195,188), true);
}

// ─────────────────────────── Draw piece ──────────────────────────────────────
static void drawPiece(sf::RenderTarget& rt, int r, int c, int player, bool last)
{
    float x = CX(c), y = CY(r);
    dCircle(rt, x+2.f, y+3.f, PIECE_R+1.f, C_SHADOW);
    Color fill = (player==BLACK) ? C_BLACK_P : C_WHITE_P;
    Color bdr  = (player==BLACK) ? Color(65,65,65) : Color(128,125,115);
    dCircle(rt, x, y, PIECE_R, fill, bdr, 2.f);
    float hx = x - PIECE_R*0.32f, hy = y - PIECE_R*0.32f;
    if (player == WHITE) dCircle(rt, hx, hy, 5.f, Color(255,255,255,200));
    else                 dCircle(rt, hx, hy, 4.f, Color(80,80,80,180));
    if (last) dCircle(rt, x, y, 4.5f, C_LAST);
}

// ─────────────────────────── Draw board ──────────────────────────────────────
static void drawBoard(sf::RenderTarget& rt)
{
    dRect(rt, MR(0, 0, BOARD_PX, BOARD_PX), C_BOARD, C_GRID, 2.f);

    // Lưới
    sf::VertexArray va(sf::PrimitiveType::Lines, (size_t)(4*BOARD_SIZE));
    for (int i = 0; i < BOARD_SIZE; i++) {
        va[(size_t)(4*i+0)] = {{CX(0),            CY(i)}, C_GRID};
        va[(size_t)(4*i+1)] = {{CX(BOARD_SIZE-1), CY(i)}, C_GRID};
        va[(size_t)(4*i+2)] = {{CX(i), CY(0)},            C_GRID};
        va[(size_t)(4*i+3)] = {{CX(i), CY(BOARD_SIZE-1)}, C_GRID};
    }
    rt.draw(va);

    // Chấm đánh dấu
    static const int DOTS[][2] = {
        {3,3},{3,7},{3,11},{7,3},{7,7},{7,11},{11,3},{11,7},{11,11}
    };
    for (auto& d : DOTS) dCircle(rt, CX(d[1]), CY(d[0]), 4.f, C_DOT);

    // Nhãn cột / hàng
    for (int i = 0; i < BOARD_SIZE; i++) {
        dText(rt, std::string(1,(char)('A'+i)), CX(i)-5.f, 4.f,     10, C_GRID);
        dText(rt, std::to_string(i+1),          3.f,        CY(i)-8.f, 10, C_GRID);
    }

    // Highlight nước cuối
    auto lm = g_game.lastMove();
    if (lm.r >= 0) {
        sf::RectangleShape sq({PIECE_R*2.f, PIECE_R*2.f});
        sq.setOrigin({PIECE_R, PIECE_R});
        sq.setPosition({CX(lm.c), CY(lm.r)});
        sq.setFillColor(Color::Transparent);
        sq.setOutlineColor(C_LAST);
        sq.setOutlineThickness(2.f);
        rt.draw(sq);
    }

    // Quân cờ
    for (int r = 0; r < BOARD_SIZE; r++)
        for (int c = 0; c < BOARD_SIZE; c++) {
            int p = g_game.board[r][c];
            if (p == EMPTY) continue;
            drawPiece(rt, r, c, p, lm.r==r && lm.c==c);
        }

    // Đường thắng
    if (g_game.gameOver && g_game.winInfo.found) {
        auto& wi = g_game.winInfo;
        dThickLine(rt, {CX(wi.c1), CY(wi.r1)}, {CX(wi.c2), CY(wi.r2)}, 5.f, C_WIN);
        // Vẽ lại quân trên đường thắng cho rõ
        int dc = wi.c2-wi.c1, dr = wi.r2-wi.r1;
        int len = std::max(std::abs(dc), std::abs(dr));
        for (int s = 0; s <= len && len > 0; s++) {
            int rr = wi.r1 + dr*s/len, cc = wi.c1 + dc*s/len;
            if (rr>=0&&rr<BOARD_SIZE&&cc>=0&&cc<BOARD_SIZE)
                drawPiece(rt, rr, cc, g_game.board[rr][cc], lm.r==rr&&lm.c==cc);
        }
    }

    // Hover
    if (g_hoverR>=0 && g_game.isValid(g_hoverR,g_hoverC) && !g_botPend && !g_game.gameOver) {
        sf::CircleShape hc(PIECE_R-2.f);
        hc.setOrigin({PIECE_R-2.f, PIECE_R-2.f});
        hc.setPosition({CX(g_hoverC), CY(g_hoverR)});
        hc.setFillColor(Color::Transparent);
        hc.setOutlineColor(Color(140,140,140,210));
        hc.setOutlineThickness(2.f);
        rt.draw(hc);
    }
}

// ─────────────────────────── Draw side panel ─────────────────────────────────
static void drawSidePanel(sf::RenderTarget& rt, Vector2f mp)
{
    float px = BOARD_PX;
    float H  = WIN_H - SBAR_H;

    dRect(rt, MR(px, 0, SIDE_W, H), C_PANEL, C_PBD, 1.f);
    g_btns.clear();

    float y = 12.f;

    // Tiêu đề
    {
        auto rc = MR(px+8, y, SIDE_W-16, 34);
        dRect(rt, rc, Color(78,52,18), Color(45,32,8), 1.f);
        dTextC(rt, "CO CARO", rc, 16, Color(240,220,158), true);
        y += 44;
    }

    // Chế độ
    dText(rt, "CHE DO", px+12, y, 9, C_TXT2, true); y += 15;
    {
        auto rc = MR(px+8, y, SIDE_W-16, 24);
        dRect(rt, rc, Color(235,224,196), C_PBD, 1.f);
        dTextC(rt, g_pvp ? "Nguoi vs Nguoi" : "Nguoi vs Bot", rc, 12, C_TXT);
        y += 30;
    }

    // Độ khó (chỉ khi PvE)
    if (!g_pvp) {
        dText(rt, "DO KHO", px+12, y, 9, C_TXT2, true); y += 15;
        float bw3 = (SIDE_W - 20.f) / 3.f;
        struct DI { Difficulty d; const char* lbl; BtnAct act; }
        diffs[] = {
            {Difficulty::EASY,  "De",  BTN_EASY},
            {Difficulty::MEDIUM,"Vua", BTN_MED},
            {Difficulty::HARD,  "Kho", BTN_HARD}
        };
        for (int i = 0; i < 3; i++) {
            bool sel = (g_diff == diffs[i].d);
            auto rc = MR(px+8+i*bw3+1.f, y, bw3-2.f, 26);
            Color bg = sel ? C_GREEN : Color(235,224,196);
            Color bdr= sel ? Color(22,95,22) : C_PBD;
            Color tc = sel ? Color(255,255,255) : C_TXT;
            dRect(rt, rc, bg, bdr, 1.f);
            dTextC(rt, diffs[i].lbl, rc, 12, tc, sel);
            g_btns.push_back({rc, diffs[i].lbl, bg, sel ? C_GH : Color(215,205,178),
                               tc, true, diffs[i].act});
        }
        y += 32;
    }

    y += 4;

    // Tỉ số
    dText(rt, "TI SO", px+12, y, 9, C_TXT2, true); y += 15;
    {
        auto rc = MR(px+8, y, SIDE_W-16, 56);
        dRect(rt, rc, Color(235,224,196), C_PBD, 1.f);

        dCircle(rt, px+26, y+14, 11, C_BLACK_P, Color(60,60,60), 1.f);
        dText(rt, std::to_string(g_game.scoreBlack), px+40, y+2, 22, C_TXT, true);

        dTextC(rt, ":", MR(px+SIDE_W/2-10, y+4, 20, 22), 18, C_TXT2, true);

        dCircle(rt, px+SIDE_W-26, y+14, 11, C_WHITE_P, Color(128,125,115), 1.f);
        {
            std::string ws = std::to_string(g_game.scoreWhite);
            dText(rt, ws, px+SIDE_W-42-(ws.size()>1?18.f:9.f), y+2, 22, C_TXT, true);
        }

        float hw = (SIDE_W-16)*.5f;
        const char* lb = g_pvp ? "Nguoi 1" : (g_human==BLACK ? "Ban" : "Bot");
        const char* lw = g_pvp ? "Nguoi 2" : (g_human==BLACK ? "Bot" : "Ban");
        dTextC(rt, lb, MR(px+8,      y+34, hw, 20), 10, C_TXT2);
        dTextC(rt, lw, MR(px+8+hw,   y+34, hw, 20), 10, C_TXT2);
        y += 62;
    }

    y += 6;

    // Lượt đi
    dText(rt, "LUOT DI", px+12, y, 9, C_TXT2, true); y += 15;
    {
        auto rc = MR(px+8, y, SIDE_W-16, 44);
        std::string msg;
        Color bg, tc;

        if (g_game.gameOver) {
            msg = (g_game.winner==3) ? "HOA!" :
                  (g_game.winner==BLACK) ? "DEN THANG!" : "TRANG THANG!";
            bg = Color(225,220,212); tc = C_RED;
        } else if (g_botPend) {
            msg = "Bot dang nghi...";
            bg = Color(255,242,204); tc = Color(178,98,0);
        } else {
            bool mine = g_pvp || (g_game.currentPlayer==g_human);
            if (g_pvp)
                msg = (g_game.currentPlayer==BLACK) ? "Den - Nguoi 1" : "Trang - Nguoi 2";
            else
                msg = mine ?
                      ((g_game.currentPlayer==BLACK) ? "Den - Luot ban" : "Trang - Luot ban") :
                      "Bot dang chuan bi...";
            bg = (g_game.currentPlayer==BLACK) ? Color(28,28,28) : Color(248,248,242);
            tc = (g_game.currentPlayer==BLACK) ? Color(238,238,238) : C_TXT;
        }
        dRect(rt, rc, bg, C_PBD, 1.f);
        dTextC(rt, msg, rc, 12, tc, true);
        y += 52;
    }

    dText(rt, "So nuoc: " + std::to_string((int)g_game.history.size()),
          px+12, y, 11, C_TXT2);

    // ── Nút bấm ở cuối ──
    float by = WIN_H - SBAR_H - 10.f - 3*(38.f + 8.f);

    auto addBtn = [&](const char* lbl, Color bg, Color bgh, bool en, BtnAct act) {
        Btn btn{MR(px+10, by, SIDE_W-20, 38), lbl, bg, bgh, C_BTN_TXT, en, act};
        g_btns.push_back(btn);
        dBtn(rt, g_btns.back(), mp);
        by += 46.f;
    };

    addBtn("Van Moi  (F2)",     C_BTN,  C_BTN_H, true,   BTN_NEW);
    addBtn("Di lai  (Ctrl+Z)",  C_GREEN, C_GH,
           !g_game.history.empty() && !g_botPend, BTN_UNDO);
    addBtn(g_pvp ? "Bat Bot AI" : "Tat Bot (PvP)",
           C_BLUE, C_BLUEH, true, BTN_MODE);
}

// ─────────────────────────── Draw status bar ─────────────────────────────────
static void drawStatusBar(sf::RenderTarget& rt)
{
    float y = WIN_H - SBAR_H;
    dRect(rt, MR(0, y, WIN_W, SBAR_H), C_SBAR);
    dRect(rt, MR(0, y, WIN_W, 1.f), C_PBD);

    std::string msg;
    if (g_game.gameOver)
        msg = (g_game.winner==3) ? "  Hoa!  Nhan F2 de choi van moi." :
              (g_game.winner==BLACK) ? "  Den thang!  Nhan F2 de choi van moi." :
                                       "  Trang thang!  Nhan F2 de choi van moi.";
    else if (g_botPend)
        msg = "  Bot dang suy nghi...";
    else {
        bool mine = g_pvp || (g_game.currentPlayer==g_human);
        msg  = "  Luot: ";
        msg += (g_game.currentPlayer==BLACK) ? "Den" : "Trang";
        msg += mine ? " — Nhan vao ban co de dat quan" : " — Dang cho bot...";
    }
    dText(rt, msg, 8.f, y+9.f, 12, C_SBARTX);
}

// ─────────────────────────── Game actions ────────────────────────────────────
static void StartNew()
{
    g_botPend = false;
    g_game.reset();
    if (g_bot) { delete g_bot; g_bot = nullptr; }
    if (!g_pvp) {
        int bp = (g_human==BLACK) ? WHITE : BLACK;
        g_bot = new Bot(bp, g_diff);
        if (g_human == WHITE) {
            g_botPend = true;
            g_botClock.restart();
        }
    }
}

static void PlayerMove(int r, int c)
{
    if (g_botPend || g_game.gameOver) return;
    if (!g_pvp && g_game.currentPlayer != g_human) return;
    if (!g_game.place(r, c)) return;
    if (!g_pvp && !g_game.gameOver && g_bot) {
        g_botPend = true;
        g_botClock.restart();
    }
}

static void BotMove()
{
    if (!g_bot || g_game.gameOver) { g_botPend = false; return; }
    Move m = g_bot->getBestMove(g_game);
    g_game.place(m.r, m.c);
    g_botPend = false;
}

static void Undo()
{
    if (g_botPend) return;
    if (!g_pvp && g_bot) {
        g_game.undo();
        if (!g_game.history.empty()) g_game.undo();
    } else {
        g_game.undo();
    }
}

// ─────────────────────────── Font loading ────────────────────────────────────
static bool loadFont()
{
    static const char* PATHS[] = {
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/ubuntu/Ubuntu-R.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
        "/usr/share/fonts/truetype/freefont/FreeSans.ttf",
        "/usr/share/fonts/TTF/DejaVuSans.ttf",
        "DejaVuSans.ttf",
        nullptr
    };
    for (int i = 0; PATHS[i]; i++)
        if (g_font.openFromFile(PATHS[i])) return true;   // SFML 3.0
    return false;
}

// ─────────────────────────── main ────────────────────────────────────────────
int main()
{
    g_fontOK = loadFont();

    // SFML 3.0: VideoMode nhận Vector2u
    sf::RenderWindow window(
        sf::VideoMode({(unsigned)WIN_W, (unsigned)WIN_H}),
        "Co Caro - Gomoku",
        sf::Style::Titlebar | sf::Style::Close
    );
    window.setFramerateLimit(60);

    StartNew();

    while (window.isOpen()) {
        // ── Bot trigger ──
        if (g_botPend && g_botClock.getElapsedTime().asMilliseconds() > 350)
            BotMove();

        // ── SFML 3.0 event loop ──
        while (const auto event = window.pollEvent()) {

            if (event->is<sf::Event::Closed>()) {
                window.close();
            }

            if (const auto* e = event->getIf<sf::Event::KeyPressed>()) {
                using K = sf::Keyboard::Key;
                if (e->code == K::F2) {
                    StartNew();
                } else if (e->code == K::Z &&
                           (sf::Keyboard::isKeyPressed(K::LControl) ||
                            sf::Keyboard::isKeyPressed(K::RControl))) {
                    Undo();
                } else if (e->code == K::Escape) {
                    window.close();
                }
            }

            if (const auto* e = event->getIf<sf::Event::MouseMoved>()) {
                int r, c;
                if (HitCell((float)e->position.x, (float)e->position.y, r, c)) {
                    g_hoverR = r; g_hoverC = c;
                } else {
                    g_hoverR = g_hoverC = -1;
                }
            }

            if (const auto* e = event->getIf<sf::Event::MouseButtonPressed>()) {
                if (e->button == sf::Mouse::Button::Left) {
                    Vector2f mp((float)e->position.x, (float)e->position.y);
                    bool handled = false;

                    for (auto& btn : g_btns) {
                        if (!btn.hit(mp)) continue;
                        handled = true;
                        switch (btn.act) {
                        case BTN_NEW:  StartNew(); break;
                        case BTN_UNDO: Undo();     break;
                        case BTN_MODE: g_pvp = !g_pvp; StartNew(); break;
                        case BTN_EASY: g_diff = Difficulty::EASY;   StartNew(); break;
                        case BTN_MED:  g_diff = Difficulty::MEDIUM; StartNew(); break;
                        case BTN_HARD: g_diff = Difficulty::HARD;   StartNew(); break;
                        }
                        break;
                    }

                    if (!handled) {
                        int r, c;
                        if (HitCell(mp.x, mp.y, r, c)) PlayerMove(r, c);
                    }
                }
            }
        } // end pollEvent

        // ── Render ──
        window.clear(C_PANEL);

        auto mpi = sf::Mouse::getPosition(window);
        Vector2f mp((float)mpi.x, (float)mpi.y);

        drawBoard(window);
        drawSidePanel(window, mp);
        drawStatusBar(window);

        window.display();
    }

    delete g_bot;
    return 0;
}
