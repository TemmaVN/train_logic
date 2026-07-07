// knight_quest_gui.cpp  –  SFML 3 GUI version
// Build:  make gui   hoac   make

#include <SFML/Graphics.hpp>
#include <vector>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <algorithm>
#include <string>
#include <sstream>
#include <iomanip>

// ─────────────────────────────────────────────────────────────
// Constants
// ─────────────────────────────────────────────────────────────
static constexpr unsigned WIN_W = 960u;
static constexpr unsigned WIN_H = 540u;
static constexpr float    GND_Y = 430.f;   // Y tọa độ mặt đất (feet của nhân vật)
static constexpr float    GND_H = 110.f;   // Chiều cao khối đất

static constexpr float GRAVITY     = 1500.f;
static constexpr float JUMP_VEL    = -640.f;
static constexpr float PLAYER_SPD  = 230.f;   // px/s
static constexpr float BULLET_SPD  = 620.f;
static constexpr float SKEL_CHASE  = 115.f;
static constexpr float SKEL_PATROL = 55.f;
static constexpr float SKEL_DETECT = 310.f;   // px
static constexpr float SHOOT_CD    = 0.30f;   // giây
static constexpr float INVINC_T    = 1.6f;
static constexpr float STAGE_CD    = 3.2f;

// ─────────────────────────────────────────────────────────────
// Palette
// ─────────────────────────────────────────────────────────────
static const sf::Color C_SKY1    {90,  152, 222};
static const sf::Color C_SKY2    {175, 212, 242};
static const sf::Color C_GROUND  {90,  58,  28};
static const sf::Color C_GRASS   {48,  165, 78};
static const sf::Color C_GOLD    {255, 195, 48};
static const sf::Color C_ARMOR   {155, 118, 38};
static const sf::Color C_IRON    {118, 118, 132};
static const sf::Color C_SKIN    {240, 190, 138};
static const sf::Color C_BONE    {230, 228, 212};
static const sf::Color C_BONE2   {175, 173, 158};
static const sf::Color C_FIRE_A  {255, 85,  0};
static const sf::Color C_FIRE_B  {255, 208, 0};
static const sf::Color C_FWALL   {210, 25,  25};
static const sf::Color C_PINK    {255, 98,  200};
static const sf::Color C_CROWN   {255, 212, 48};
static const sf::Color C_CYAN    {98,  228, 255};
static const sf::Color C_DARK    {28,  28,  28};
static const sf::Color C_WHITE   {255, 255, 255};
static const sf::Color C_RED_HP  {218, 48,  48};
static const sf::Color C_DARK_HP {78,  28,  28};
static const sf::Color C_SEMIBLK {0,   0,   0,  175};

// ─────────────────────────────────────────────────────────────
// Stage data
// ─────────────────────────────────────────────────────────────
struct StageData {
    float worldW, princessX;
    std::vector<float>                    skelX;
    std::vector<std::pair<float,float>>   pillars;   // {x, height}
    float wallSpeed, wallStart;
    int   skelHP;
};

static const std::vector<StageData> STAGES = {
    // Màn 1
    { 3200.f, 3060.f,
      {380,680,1050,1420,1780,2200,2620,2930},
      {{210,82},{510,115},{840,88},{1160,135},{1520,90},{1890,115},{2340,105},{2740,125}},
      46.f, -420.f, 3 },
    // Màn 2
    { 4800.f, 4660.f,
      {290,560,840,1120,1420,1760,2100,2480,2860,3280,3680,4080,4420},
      {{175,105},{445,138},{715,108},{985,155},{1285,118},{1615,148},{1945,128},{2305,158},{2685,115},{3055,168},{3455,138},{3855,128},{4255,158}},
      78.f, -520.f, 5 },
    // Màn 3
    { 6400.f, 6260.f,
      {245,470,695,920,1155,1395,1650,1905,2160,2460,2760,3060,3410,3760,4110,4460,4810,5160,5510,5860,6110},
      {{145,118},{375,158},{615,128},{855,175},{1095,138},{1335,168},{1590,148},{1845,178},{2100,138},{2400,168},{2700,158},{3000,185},{3350,158},{3700,178},{4050,158},{4400,185},{4750,168},{5100,178},{5450,158},{5800,185},{6100,168}},
      122.f, -600.f, 8 }
};

// ─────────────────────────────────────────────────────────────
// Game structs
// ─────────────────────────────────────────────────────────────
struct Bullet { float x, y, vx; bool alive; };

struct Skeleton {
    float x, y, vy;
    int   hp, maxHp;
    float dir, attackCD, patrolTimer, patrolDir, invincTimer;
    bool  alive, onGround, aggro;
};

struct FirePillar { float x, h; };

struct Player {
    float x, y, vy;
    int   hp, maxHp;
    float dir, shootCD, invincTimer, shootAnim;
    bool  onGround;
};

// ─────────────────────────────────────────────────────────────
// Global state
// ─────────────────────────────────────────────────────────────
static Player               gP;
static std::vector<Skeleton>  gSkels;
static std::vector<Bullet>    gBullets;
static std::vector<FirePillar> gPillars;
static float  gFireWallX  = -400.f, gFireWallSpd = 46.f;
static float  gCameraX    = 0.f, gBaseCamX = 0.f;
static float  gWorldW     = 0.f, gPrincessX = 0.f;
static int    gStageIdx   = 0, gScore = 0;
static bool   gGameOver   = false, gVictory = false;
static bool   gStageCleared = false;
static float  gStageClearTimer = 0.f;
static float  gShakeTimer = 0.f, gTime = 0.f;
static bool   gShowTitle  = true;

// ─────────────────────────────────────────────────────────────
// Draw helpers
// ─────────────────────────────────────────────────────────────
static void fillRect(sf::RenderTarget& rt,
                     float x, float y, float w, float h, sf::Color c)
{
    sf::RectangleShape r({w, h});
    r.setFillColor(c);
    r.setPosition({x, y});
    rt.draw(r);
}

// Helper: tạo màu từ float (tự clamp 0-255)
static sf::Color mkCol(float r, float g, float b, float a = 255.f)
{
    auto cl = [](float v) -> uint8_t {
        return static_cast<uint8_t>(v < 0.f ? 0 : v > 255.f ? 255 : v);
    };
    return sf::Color(cl(r), cl(g), cl(b), cl(a));
}

static void drawText(sf::RenderTarget& rt, sf::Font& font,
                     const std::string& s, float x, float y,
                     unsigned sz, sf::Color col, bool shadow = true)
{
    if (shadow) {
        sf::Text sh(font, s, sz);
        sh.setFillColor({0, 0, 0, 160});
        sh.setPosition({x + 2.f, y + 2.f});
        rt.draw(sh);
    }
    sf::Text t(font, s, sz);
    t.setFillColor(col);
    t.setPosition({x, y});
    rt.draw(t);
}

// ─────────────────────────────────────────────────────────────
// Draw: Background
// ─────────────────────────────────────────────────────────────
static void drawBackground(sf::RenderTarget& rt, float camX, float t)
{
    // Sky gradient (2 strips)
    fillRect(rt, 0, 0,       WIN_W, WIN_H * .55f, C_SKY1);
    fillRect(rt, 0, WIN_H * .55f, WIN_W, WIN_H * .45f, C_SKY2);

    // Sun
    sf::CircleShape sun(48.f);
    sun.setFillColor({255, 245, 100});
    sun.setPosition({(float)WIN_W - 130.f, 18.f});
    rt.draw(sun);
    // Glow ring
    sf::CircleShape glow(60.f);
    glow.setFillColor({255, 245, 100, 60});
    glow.setPosition({(float)WIN_W - 142.f, 6.f});
    rt.draw(glow);

    // Clouds (parallax 0.18)
    float co = std::fmod(camX * .18f, (float)WIN_W + 220.f);
    auto cloud = [&](float cx, float cy) {
        float rx = cx - co;
        if (rx < -200.f) rx += WIN_W + 220.f;
        if (rx > WIN_W + 10.f) return;
        fillRect(rt, rx,      cy,      90, 28, {255, 255, 255, 215});
        fillRect(rt, rx - 22, cy + 6,  130, 22, {255, 255, 255, 215});
        fillRect(rt, rx + 12, cy - 16, 60,  28, {255, 255, 255, 215});
    };
    cloud(80,  55); cloud(340, 85); cloud(590, 48);
    cloud(790, 72); cloud(1000, 60);

    // Far mountains (parallax 0.12)
    float mo = std::fmod(camX * .12f, (float)WIN_W + 350.f);
    auto mtn = [&](float mx, float mh, sf::Color c) {
        float rx = mx - mo;
        if (rx < -250.f) rx += WIN_W + 350.f;
        if (rx > WIN_W + 10.f) return;
        for (float i = 0; i < mh; i += 5.f) {
            float hw = (mh - i) * .85f;
            fillRect(rt, rx - hw / 2.f + mh / 2.f, WIN_H - GND_H - mh + i, hw, 6, c);
        }
    };
    sf::Color mc1{95, 115, 148, 185};
    sf::Color mc2{75, 98, 130, 185};
    mtn(0,   145, mc1); mtn(210, 185, mc2); mtn(460, 128, mc1);
    mtn(660, 165, mc2); mtn(870, 138, mc1);

    // Ground
    fillRect(rt, 0, WIN_H - GND_H,      WIN_W, GND_H, C_GROUND);
    fillRect(rt, 0, WIN_H - GND_H,      WIN_W, 14.f,  C_GRASS);
    // Pebbles
    for (int i = 0; i < 22; i++) {
        float gx = std::fmod((float)(i * 139 + 48) - std::fmod(camX, 139.f), (float)WIN_W);
        fillRect(rt, gx, WIN_H - GND_H + 16, 6, 4, {75, 52, 28});
    }
}

// ─────────────────────────────────────────────────────────────
// Draw: Fire pillar (cột lửa)
// ─────────────────────────────────────────────────────────────
static void drawFirePillar(sf::RenderTarget& rt, const FirePillar& fp, float t)
{
    float sx = fp.x - gCameraX;
    if (sx < -40.f || sx > WIN_W + 40.f) return;

    float sy  = GND_Y;
    float pw  = 24.f;

    // Outer flame (orange→red)
    for (float y = sy; y > sy - fp.h; y -= 7.f) {
        float frac  = (sy - y) / fp.h;
        float pulse = .5f + .5f * std::sin(t * 9.f + frac * 3.f);
        sf::Color c = mkCol(200 + 55*pulse, 65 + 55*pulse*frac, 0);
        float fw = pw * (.8f + frac * .3f) + pulse * 5.f;
        fillRect(rt, sx - fw / 2.f + pw / 2.f, y - 8, fw, 10, c);
    }
    // Inner core (yellow)
    float ih = fp.h * .55f;
    for (float y = sy; y > sy - ih; y -= 7.f) {
        float frac  = (sy - y) / ih;
        float pulse = .5f + .5f * std::sin(t * 13.f + frac * 2.f);
        sf::Color c = mkCol(255, 185 + 68*pulse, 15*pulse);
        float fw = pw * .38f + pulse * 2.f;
        fillRect(rt, sx - fw / 2.f + pw / 2.f, y - 8, fw, 10, c);
    }
    // Embers
    for (int i = 0; i < 4; i++) {
        float ef   = std::fmod(t * 1.6f + i * .4f, 1.f);
        float ex   = sx + pw / 2.f + std::sin(t * 3.f + i) * pw * .7f;
        float ey   = sy - fp.h * ef - 4.f;
        float er   = 3.5f * (1.f - ef);
        if (er > .5f) {
            sf::CircleShape em(er);
            em.setFillColor(mkCol(255, 150, 0, 240*(1.f-ef)));
            em.setPosition({ex - er, ey - er});
            rt.draw(em);
        }
    }
}

// ─────────────────────────────────────────────────────────────
// Draw: Fire wall (tường lửa)
// ─────────────────────────────────────────────────────────────
static void drawFireWall(sf::RenderTarget& rt, float wallX, float t)
{
    float sx = wallX - gCameraX;
    if (sx > (float)WIN_W) return;

    // Dark filled area
    float filled = std::min(sx, (float)WIN_W);
    if (filled > 0.f) fillRect(rt, 0, 0, filled, WIN_H, {165, 18, 18, 200});

    // Flame edge
    float el = std::max(0.f, sx - 50.f);
    float er = std::min((float)WIN_W, sx + 10.f);
    for (float ex = el; ex < er; ex += 4.f) {
        float frac = (ex - el) / (er - el);
        for (float ey = 0.f; ey < WIN_H; ey += 7.f) {
            float pulse = .5f + .5f * std::sin(t * 13.f + ey * .06f + ex * .08f);
            sf::Color c = mkCol(195 + 58*pulse*frac, 28*pulse*frac, 0, 175 + 78*frac);
            fillRect(rt, ex, ey, 5, 9, c);
        }
    }
    // Warning flash at leading edge
    float fa = 90.f + 90.f * std::sin(t * 16.f);
    fillRect(rt, std::max(0.f, sx), 0, 10, WIN_H, mkCol(255, 95, 0, fa));
}

// ─────────────────────────────────────────────────────────────
// Draw: Knight (hiệp sĩ)
// ─────────────────────────────────────────────────────────────
static void drawKnight(sf::RenderTarget& rt,
                       float wx, float wy, float dir,
                       float shootAnim, float invincTimer, float t)
{
    if (invincTimer > 0.f) {
        int fr = (int)(invincTimer / .08f);
        if (fr % 2 == 0) return;
    }
    float sx = wx - gCameraX, sy = wy;

    // Boots
    fillRect(rt, sx + 2,  sy - 12, 11, 12, C_IRON);
    fillRect(rt, sx + 19, sy - 12, 11, 12, C_IRON);
    // Trousers
    fillRect(rt, sx + 3,  sy - 28, 11, 16, C_ARMOR);
    fillRect(rt, sx + 18, sy - 28, 11, 16, C_ARMOR);
    // Chest (gold)
    fillRect(rt, sx,      sy - 46, 32, 18, C_GOLD);
    // Armor detail
    fillRect(rt, sx + 14, sy - 46, 4,  18, C_ARMOR);
    fillRect(rt, sx,      sy - 37, 32,  4, C_ARMOR);
    // Arms
    fillRect(rt, sx - 5,  sy - 46, 8, 18, C_IRON);
    fillRect(rt, sx + 29, sy - 46, 8, 18, C_IRON);
    // Head (skin)
    fillRect(rt, sx + 6,  sy - 56, 20, 12, C_SKIN);
    // Helmet
    fillRect(rt, sx + 4,  sy - 64, 24, 10, C_IRON);
    // Visor slits
    fillRect(rt, sx + 6,  sy - 56, 6,  4,  C_DARK);
    fillRect(rt, sx + 20, sy - 56, 6,  4,  C_DARK);
    // Plume
    for (int i = 0; i < 5; i++)
        fillRect(rt, sx + 12 + i * 2, sy - 64 - i * 3 - 2, 4, 8,
                 mkCol(255, 80 + i * 30, 0));

    // Gun
    float gx = (dir > 0) ? sx + 32 : sx - 24;
    float gy = sy - 42;
    fillRect(rt, gx, gy, 24, 9, C_IRON);
    if (dir > 0)
        fillRect(rt, gx + 22, gy + 1, 5, 7, C_DARK);
    else
        fillRect(rt, gx - 5,  gy + 1, 5, 7, C_DARK);

    // Muzzle flash
    if (shootAnim > .12f) {
        float fx = (dir > 0) ? gx + 26 : gx - 14;
        fillRect(rt, fx - 5,  gy - 5, 14, 18, {255, 245, 100, 210});
        fillRect(rt, fx - 3,  gy - 2, 10, 12, C_WHITE);
    }
}

// ─────────────────────────────────────────────────────────────
// Draw: Skeleton (bộ xương)
// ─────────────────────────────────────────────────────────────
static void drawSkeleton(sf::RenderTarget& rt, const Skeleton& sk, float t)
{
    if (!sk.alive) return;
    float sx = sk.x - gCameraX, sy = sk.y;
    if (sx < -60 || sx > WIN_W + 60) return;

    if (sk.invincTimer > 0.f) {
        if ((int)(sk.invincTimer / .07f) % 2 == 0) {
            fillRect(rt, sx, sy - 58, 26, 58, {255, 80, 80, 155});
            return;
        }
    }

    // Feet
    fillRect(rt, sx + 2,  sy - 9,  9, 9, C_BONE);
    fillRect(rt, sx + 16, sy - 9,  9, 9, C_BONE);
    // Shins
    fillRect(rt, sx + 4,  sy - 26, 6, 17, C_BONE);
    fillRect(rt, sx + 16, sy - 26, 6, 17, C_BONE);
    // Hip
    fillRect(rt, sx + 2,  sy - 30, 22, 4, C_BONE);
    // Ribcage
    fillRect(rt, sx + 5,  sy - 46, 16, 16, C_BONE);
    for (int i = 0; i < 3; i++)
        fillRect(rt, sx + 5, sy - 46 + i * 5, 16, 2, C_BONE2);
    // Skull
    fillRect(rt, sx + 3,  sy - 58, 20, 14, C_BONE);
    // Eye sockets
    fillRect(rt, sx + 5,  sy - 56, 5, 5, C_DARK);
    fillRect(rt, sx + 16, sy - 56, 5, 5, C_DARK);
    // Teeth
    for (int i = 0; i < 4; i++)
        fillRect(rt, sx + 5 + i * 4, sy - 46, 3, 4, C_BONE);

    // Knife arm
    if (sk.dir > 0) {
        fillRect(rt, sx + 26, sy - 44, 16, 5, C_BONE);      // arm
        fillRect(rt, sx + 40, sy - 50, 5,  16, C_IRON);     // blade
        fillRect(rt, sx + 40, sy - 54, 5,  6, {205, 205, 225}); // shine
    } else {
        fillRect(rt, sx - 16, sy - 44, 16, 5, C_BONE);
        fillRect(rt, sx - 20, sy - 50, 5,  16, C_IRON);
        fillRect(rt, sx - 20, sy - 54, 5,  6, {205, 205, 225});
    }

    // HP bar
    if (sk.hp < sk.maxHp) {
        float bw = 32.f, bx = sx + 13.f - bw / 2.f, by = sy - 72.f;
        fillRect(rt, bx, by, bw, 6, C_DARK_HP);
        fillRect(rt, bx, by, bw * sk.hp / (float)sk.maxHp, 6, C_RED_HP);
    }
}

// ─────────────────────────────────────────────────────────────
// Draw: Princess (công chúa)
// ─────────────────────────────────────────────────────────────
static void drawPrincess(sf::RenderTarget& rt, float wx, float wy, float t)
{
    float sx = wx - gCameraX, sy = wy;
    if (sx < -80 || sx > WIN_W + 80) return;

    float wave = std::sin(t * 2.8f) * 9.f;
    // Dress (wide base)
    fillRect(rt, sx - 18, sy - 28, 64, 28, C_PINK);
    fillRect(rt, sx - 4,  sy - 42, 36, 14, C_PINK);
    // Body
    fillRect(rt, sx + 2,  sy - 58, 24, 18, {255, 148, 218});
    // Head
    fillRect(rt, sx + 4,  sy - 72, 20, 18, C_SKIN);
    // Hair
    fillRect(rt, sx + 2,  sy - 80, 24, 10, {255, 210, 78});
    fillRect(rt, sx + 2,  sy - 72, 6,  10, {255, 210, 78});
    fillRect(rt, sx + 20, sy - 72, 6,  10, {255, 210, 78});
    // Eyes
    fillRect(rt, sx + 7,  sy - 68, 5, 4, {58, 38, 78});
    fillRect(rt, sx + 16, sy - 68, 5, 4, {58, 38, 78});
    fillRect(rt, sx + 8,  sy - 60, 12, 2, {195, 98, 128});
    // Crown
    fillRect(rt, sx + 4,  sy - 84, 20, 5, C_CROWN);
    fillRect(rt, sx + 4,  sy - 94, 5,  12, C_CROWN);
    fillRect(rt, sx + 13, sy - 96, 5,  14, C_CROWN);
    fillRect(rt, sx + 22, sy - 94, 5,  12, C_CROWN);
    fillRect(rt, sx + 5,  sy - 92, 3, 3, {255, 48, 48});
    fillRect(rt, sx + 14, sy - 94, 3, 3, {48,  98, 255});
    fillRect(rt, sx + 23, sy - 92, 3, 3, {48, 195, 48});
    // Waving arms
    fillRect(rt, sx - 10,  sy - 55 + wave, 12, 9, C_SKIN);
    fillRect(rt, sx + 26,  sy - 55 - wave, 12, 9, C_SKIN);
}

// ─────────────────────────────────────────────────────────────
// Draw: Bullet
// ─────────────────────────────────────────────────────────────
static void drawBullet(sf::RenderTarget& rt, const Bullet& b)
{
    float sx = b.x - gCameraX;
    if (sx < -20 || sx > WIN_W + 20) return;
    float sy = b.y;
    fillRect(rt, sx - 2, sy - 4, 20, 8, {100, 232, 255, 60});
    fillRect(rt, sx,     sy - 3, 16, 6, C_CYAN);
    // Trail
    float td = (b.vx > 0) ? -1.f : 1.f;
    for (int i = 1; i <= 3; i++)
        fillRect(rt, sx + td * i * 7.f, sy - 2, 10, 4,
                 mkCol(98, 228, 255, 115.f - i * 32));
}

// ─────────────────────────────────────────────────────────────
// Draw: HUD + progress bar
// ─────────────────────────────────────────────────────────────
static void drawHUD(sf::RenderTarget& rt, sf::Font& font, float t)
{
    // Top bar background
    fillRect(rt, 0, 0, WIN_W, 52, {0, 0, 0, 185});

    std::ostringstream ss;
    ss << "Diem: " << std::setw(6) << std::setfill('0') << gScore;
    drawText(rt, font, "KNIGHT'S QUEST", 10, 10, 22, C_CROWN);
    drawText(rt, font, "Man " + std::to_string(gStageIdx+1) + "/3", 230, 12, 19, C_WHITE);
    drawText(rt, font, ss.str(), 340, 12, 19, C_WHITE);
    drawText(rt, font, "HP:", 565, 12, 18, C_WHITE);

    // Hearts
    for (int i = 0; i < gP.maxHp; i++) {
        float hx = 602.f + i * 30.f;
        if (i < gP.hp) {
            fillRect(rt, hx + 4,  13, 10, 8, C_RED_HP);
            fillRect(rt, hx,      17, 10, 8, C_RED_HP);
            fillRect(rt, hx + 8,  17, 10, 8, C_RED_HP);
            fillRect(rt, hx + 3,  23, 12, 8, C_RED_HP);
            fillRect(rt, hx + 7,  28, 5,  5, C_RED_HP);
        } else {
            fillRect(rt, hx + 2, 15, 14, 16, C_DARK_HP);
        }
    }

    // Fire wall proximity warning
    {
        float dist = gP.x - gFireWallX;
        if (dist < 450.f && gFireWallX > -200.f) {
            float alpha = 255.f * (1.f - dist / 450.f);
            float p = .5f + .5f * std::sin(t * 12.f);
            sf::Color wc = mkCol(255, 95*p, 0, alpha);
            drawText(rt, font, "!!! TUONG LUA DANG DEN !!!", WIN_W/2.f - 135, 12, 19, wc);
        }
    }

    // Progress bar (bottom strip)
    float by = WIN_H - 20.f, bx = 12.f, bw = WIN_W - 24.f;
    fillRect(rt, bx, by, bw, 14, {35, 35, 35, 205});

    float fw = std::max(0.f, gFireWallX) / gWorldW;
    fillRect(rt, bx, by, fw * bw, 14, {195, 38, 38, 205});

    float pp = gP.x / gWorldW;
    float ep = gPrincessX / gWorldW;
    float pbar = bx + ep * bw;
    fillRect(rt, pbar - 5, by - 5, 13, 24, C_PINK);
    drawText(rt, font, "P", pbar - 3, by - 4, 14, C_WHITE, false);

    float kbar = bx + pp * bw;
    fillRect(rt, kbar - 5, by - 3, 13, 20, C_GOLD);
    drawText(rt, font, "K", kbar - 3, by - 2, 13, C_DARK, false);
}

// ─────────────────────────────────────────────────────────────
// Draw: Overlay panels
// ─────────────────────────────────────────────────────────────
static void drawPanel(sf::RenderTarget& rt, float x, float y, float w, float h)
{
    fillRect(rt, x - 4, y - 4, w + 8, h + 8, {80, 60, 30, 220});
    fillRect(rt, x,     y,     w,     h,      {18, 14, 10, 210});
}

static void drawStageClearedOverlay(sf::RenderTarget& rt, sf::Font& font)
{
    drawPanel(rt, WIN_W/2.f - 200, WIN_H/2.f - 60, 400, 130);
    drawText(rt, font, "=== MAN " + std::to_string(gStageIdx+1) + " HOAN THANH! ===",
             WIN_W/2.f - 162, WIN_H/2.f - 48, 26, C_CROWN);
    drawText(rt, font, "+" + std::to_string(500*(gStageIdx+1)) + " diem thuong!",
             WIN_W/2.f - 100, WIN_H/2.f + 4,  20, {200, 255, 200});
    drawText(rt, font, "+1 mau hoi phuc",
             WIN_W/2.f - 90,  WIN_H/2.f + 32, 18, C_RED_HP);
}

static void drawGameOverOverlay(sf::RenderTarget& rt, sf::Font& font)
{
    drawPanel(rt, WIN_W/2.f - 220, WIN_H/2.f - 80, 440, 175);
    drawText(rt, font, "!  THUA ROI  !",
             WIN_W/2.f - 115, WIN_H/2.f - 65, 32, C_FIRE_A);
    std::ostringstream ss;
    ss << "Diem cuoi: " << gScore;
    drawText(rt, font, ss.str(),
             WIN_W/2.f - 90,  WIN_H/2.f + 0,  22, C_WHITE);
    drawText(rt, font, "[R] Choi lai          [Esc] Thoat",
             WIN_W/2.f - 145, WIN_H/2.f + 50, 18, {180, 180, 180});
}

static void drawVictoryOverlay(sf::RenderTarget& rt, sf::Font& font)
{
    drawPanel(rt, WIN_W/2.f - 270, WIN_H/2.f - 115, 540, 245);
    drawText(rt, font, "CHUC MUNG CHIEN SI!",
             WIN_W/2.f - 185, WIN_H/2.f - 100, 30, C_CROWN);
    drawText(rt, font, "Hieu si da gap duoc cong chua!",
             WIN_W/2.f - 195, WIN_H/2.f - 55,  20, C_PINK);
    drawText(rt, font, "Ho song hanh phuc mai mai  <3",
             WIN_W/2.f - 188, WIN_H/2.f - 22,  20, C_PINK);
    std::ostringstream ss;
    ss << "DIEM CUOI: " << gScore;
    drawText(rt, font, ss.str(),
             WIN_W/2.f - 90,  WIN_H/2.f + 30,  26, C_GOLD);
    drawText(rt, font, "[R] Choi lai          [Esc] Thoat",
             WIN_W/2.f - 145, WIN_H/2.f + 80,  18, {180, 180, 180});
}

static void drawTitleScreen(sf::RenderTarget& rt, sf::Font& font, float t)
{
    // Sky bg
    fillRect(rt, 0, 0, WIN_W, WIN_H, C_SKY1);
    fillRect(rt, 0, WIN_H * .5f, WIN_W, WIN_H * .5f, C_SKY2);
    fillRect(rt, 0, WIN_H - GND_H, WIN_W, GND_H, C_GROUND);
    fillRect(rt, 0, WIN_H - GND_H, WIN_W, 14, C_GRASS);

    // Title text
    drawText(rt, font, "KNIGHT'S QUEST", WIN_W/2.f - 230, 60, 62, C_GOLD);
    drawText(rt, font, "Hanh Trinh Cuu Cong Chua", WIN_W/2.f - 210, 138, 26, C_WHITE);

    float lx = 60.f;
    // Demo knight
    drawKnight(rt, lx,        GND_Y, 1, 0, 0, t);
    // Demo skeleton
    Skeleton sk{};
    sk.x = lx + 260; sk.y = GND_Y; sk.hp = 3; sk.maxHp = 3;
    sk.alive = true; sk.dir = -1; sk.aggro = true;
    drawSkeleton(rt, sk, t);
    // Demo princess
    drawPrincess(rt, lx + 520, GND_Y, t);
    // Demo fire pillar
    FirePillar fp{lx + 150, 95};
    drawFirePillar(rt, fp, t);

    // Instructions
    drawPanel(rt, WIN_W/2.f - 200, 200, 400, 200);
    drawText(rt, font, "Dieu khien:", WIN_W/2.f - 80, 212, 20, C_GOLD);
    drawText(rt, font, "A / <-   : Di trai",  WIN_W/2.f - 150, 242, 17, C_WHITE);
    drawText(rt, font, "D / ->   : Di phai",  WIN_W/2.f - 150, 264, 17, C_WHITE);
    drawText(rt, font, "W / ^    : Nhay",      WIN_W/2.f - 150, 286, 17, C_WHITE);
    drawText(rt, font, "SPACE    : Ban",       WIN_W/2.f - 150, 308, 17, C_WHITE);
    drawText(rt, font, "Esc / Q  : Thoat",    WIN_W/2.f - 150, 330, 17, C_WHITE);

    float pa = .5f + .5f * std::sin(t * 3.f);
    drawText(rt, font, ">>> Nhan ENTER de bat dau! <<<",
             WIN_W/2.f - 190, WIN_H - 70, 22,
             mkCol(255, 200 + 55*pa, 80*pa));
}

// ─────────────────────────────────────────────────────────────
// Game logic
// ─────────────────────────────────────────────────────────────
static void initStage(int idx)
{
    const StageData& s = STAGES[idx];
    gWorldW    = s.worldW;
    gPrincessX = s.princessX;

    gP.x = 65.f; gP.y = GND_Y; gP.vy = 0.f;
    gP.onGround = true; gP.dir = 1.f;
    gP.shootCD = 0.f; gP.invincTimer = 0.f; gP.shootAnim = 0.f;

    gSkels.clear();
    for (float fx : s.skelX) {
        Skeleton sk{};
        sk.x = fx; sk.y = GND_Y;
        sk.hp = s.skelHP; sk.maxHp = s.skelHP;
        sk.alive = true; sk.onGround = true;
        sk.dir = -1.f;
        sk.patrolDir = (rand() % 2) ? 1.f : -1.f;
        sk.patrolTimer = 1.4f + (rand() % 100) / 55.f;
        gSkels.push_back(sk);
    }

    gPillars.clear();
    for (auto& pd : s.pillars) gPillars.push_back({pd.first, pd.second});

    gBullets.clear();
    gFireWallX  = s.wallStart;
    gFireWallSpd = s.wallSpeed;
    gCameraX = gBaseCamX = 0.f;
    gStageCleared = false;
}

static void startGame()
{
    gStageIdx = 0; gScore = 0;
    gGameOver = false; gVictory = false;
    gP.maxHp = 5; gP.hp = 5;
    initStage(0);
}

static void updateCamera()
{
    float target = gP.x - WIN_W * .35f;
    target = std::max(0.f, std::min(target, gWorldW - WIN_W));
    gBaseCamX += (target - gBaseCamX) * .11f;

    float shake = 0.f;
    if (gShakeTimer > 0.f)
        shake = std::sin(gTime * 55.f) * gShakeTimer * 18.f;
    gCameraX = gBaseCamX + shake;
}

static void damagePlayer()
{
    gP.hp--;
    gP.invincTimer = INVINC_T;
    gShakeTimer    = .32f;
    gScore = std::max(0, gScore - 25);
    if (gP.hp <= 0) gGameOver = true;
}

static void update(float dt, bool left, bool right, bool jumpPressed, bool shootHeld)
{
    if (gGameOver || gVictory) return;

    if (gStageCleared) {
        gStageClearTimer -= dt;
        if (gStageClearTimer <= 0.f) {
            gStageCleared = false;
            gStageIdx++;
            if (gStageIdx >= (int)STAGES.size()) gVictory = true;
            else initStage(gStageIdx);
        }
        return;
    }

    // Input
    if (left)  { gP.x -= PLAYER_SPD * dt; gP.dir = -1.f; }
    if (right) { gP.x += PLAYER_SPD * dt; gP.dir =  1.f; }
    if (jumpPressed && gP.onGround) { gP.vy = JUMP_VEL; gP.onGround = false; }
    if (shootHeld && gP.shootCD <= 0.f) {
        Bullet b;
        b.x = gP.x + gP.dir * 35.f;
        b.y = gP.y - 38.f;
        b.vx = BULLET_SPD * gP.dir;
        b.alive = true;
        gBullets.push_back(b);
        gP.shootCD  = SHOOT_CD;
        gP.shootAnim = .28f;
    }

    float lb = std::max(0.f, gFireWallX + 12.f);
    gP.x = std::max(lb, std::min(gP.x, gWorldW - 32.f));

    gP.vy += GRAVITY * dt;
    gP.y  += gP.vy * dt;
    if (gP.y >= GND_Y) { gP.y = GND_Y; gP.vy = 0.f; gP.onGround = true; }

    if (gP.shootCD    > 0) gP.shootCD    -= dt;
    if (gP.shootAnim  > 0) gP.shootAnim  -= dt;
    if (gP.invincTimer > 0) gP.invincTimer -= dt;
    if (gShakeTimer   > 0) gShakeTimer   -= dt;

    // Fire wall kill
    if (gFireWallX >= 0.f && gP.x <= gFireWallX + 8.f) { gGameOver = true; return; }

    // Fire pillar damage
    if (gP.invincTimer <= 0.f) {
        for (auto& fp : gPillars) {
            if (std::abs(gP.x + 16.f - fp.x) < 14.f && gP.y >= GND_Y - fp.h) {
                damagePlayer();
                if (gGameOver) return;
                break;
            }
        }
    }

    gFireWallX += gFireWallSpd * dt;

    // Bullets
    for (auto& b : gBullets) {
        if (!b.alive) continue;
        b.x += b.vx * dt;
        if (b.x < 0 || b.x > gWorldW) { b.alive = false; continue; }
        for (auto& fp : gPillars)
            if (std::abs(b.x - fp.x) < 14.f && b.y >= GND_Y - fp.h)
                { b.alive = false; break; }
        if (!b.alive) continue;
        for (auto& sk : gSkels) {
            if (!sk.alive || sk.invincTimer > 0.f) continue;
            if (b.x >= sk.x && b.x <= sk.x + 26.f && b.y >= sk.y - 58.f && b.y <= sk.y) {
                sk.hp--; sk.invincTimer = .28f; b.alive = false; gScore += 10;
                if (sk.hp <= 0) { sk.alive = false; gScore += 100 * (gStageIdx + 1); }
                break;
            }
        }
    }
    gBullets.erase(
        std::remove_if(gBullets.begin(), gBullets.end(), [](const Bullet& b){ return !b.alive; }),
        gBullets.end());

    // Skeletons
    for (auto& sk : gSkels) {
        if (!sk.alive) continue;
        float dx   = (gP.x + 16.f) - (sk.x + 13.f);
        float dist = std::abs(dx);

        if (dist < SKEL_DETECT)           sk.aggro = true;
        else if (dist > SKEL_DETECT * 2.5f) sk.aggro = false;

        if (sk.aggro) {
            sk.dir = (dx > 0) ? 1.f : -1.f;
            sk.x  += SKEL_CHASE * sk.dir * dt;
        } else {
            sk.patrolTimer -= dt;
            if (sk.patrolTimer <= 0.f) {
                sk.patrolDir   = -sk.patrolDir;
                sk.patrolTimer = 1.1f + (rand() % 100) / 55.f;
            }
            sk.x += SKEL_PATROL * sk.patrolDir * dt;
            sk.dir = sk.patrolDir;
        }
        sk.x = std::max(12.f, std::min(sk.x, gWorldW - 38.f));
        sk.y = GND_Y;

        if (dist < 55.f && sk.attackCD <= 0.f && gP.invincTimer <= 0.f) {
            damagePlayer();
            sk.attackCD = 1.1f;
            if (gGameOver) return;
        }
        if (sk.attackCD   > 0) sk.attackCD   -= dt;
        if (sk.invincTimer > 0) sk.invincTimer -= dt;
    }

    // Stage clear
    if (gP.x >= gPrincessX - 50.f) {
        gStageCleared    = true;
        gStageClearTimer = STAGE_CD;
        gScore += 500 * (gStageIdx + 1);
        gP.hp = std::min(gP.maxHp, gP.hp + 1);
    }

    updateCamera();
}

// ─────────────────────────────────────────────────────────────
// Main render
// ─────────────────────────────────────────────────────────────
static void render(sf::RenderWindow& win, sf::Font& font)
{
    win.clear({20, 15, 10});

    drawBackground(win, gCameraX, gTime);

    drawFireWall(win, gFireWallX, gTime);

    for (auto& fp : gPillars) drawFirePillar(win, fp, gTime);
    drawPrincess(win, gPrincessX, GND_Y, gTime);
    for (auto& sk : gSkels)  drawSkeleton(win, sk, gTime);
    for (auto& b  : gBullets) drawBullet(win, b);

    drawKnight(win, gP.x, gP.y, gP.dir, gP.shootAnim, gP.invincTimer, gTime);

    drawHUD(win, font, gTime);

    if (gStageCleared) drawStageClearedOverlay(win, font);
    if (gGameOver)     drawGameOverOverlay(win, font);
    if (gVictory)      drawVictoryOverlay(win, font);

    win.display();
}

// ─────────────────────────────────────────────────────────────
// Main
// ─────────────────────────────────────────────────────────────
int main()
{
    std::srand((unsigned)std::time(nullptr));

    sf::RenderWindow window(sf::VideoMode({WIN_W, WIN_H}),
                            "Knight's Quest - Hanh Trinh Cuu Cong Chua");
    window.setFramerateLimit(60);

    // Load font (thử nhiều đường dẫn)
    sf::Font font;
    bool fontOK = false;
    for (const char* p : {
        "/usr/share/fonts/truetype/ubuntu/Ubuntu-M.ttf",
        "/usr/share/fonts/truetype/ubuntu/Ubuntu-R.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
        "/usr/share/fonts/truetype/freefont/FreeSans.ttf"
    }) {
        if (font.openFromFile(p)) { fontOK = true; break; }
    }
    if (!fontOK) return 1; // font bắt buộc

    sf::Clock clock;
    bool jumpPressed = false;

    while (window.isOpen()) {
        float dt = clock.restart().asSeconds();
        dt = std::min(dt, .05f);
        gTime += dt;

        jumpPressed = false;

        while (const auto event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) window.close();

            if (const auto* kp = event->getIf<sf::Event::KeyPressed>()) {
                using K = sf::Keyboard::Key;
                if (kp->code == K::Escape || kp->code == K::Q) window.close();

                if (gShowTitle && (kp->code == K::Enter || kp->code == K::Space)) {
                    gShowTitle = false;
                    startGame();
                }
                if (!gShowTitle) {
                    if ((gGameOver || gVictory) && kp->code == K::R) startGame();
                    if (kp->code == K::W || kp->code == K::Up) jumpPressed = true;
                }
            }
        }

        if (gShowTitle) {
            window.clear({20, 14, 10});
            // Vẫn cần state dummy cho title (dùng gTime thôi)
            static float titleCam = 0.f;
            gCameraX = titleCam;
            gWorldW  = 3200.f;
            gPrincessX = 620.f;
            drawTitleScreen(window, font, gTime);
            window.display();
            continue;
        }

        bool left  = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A) ||
                     sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left);
        bool right = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D) ||
                     sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right);
        bool shoot = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space);

        update(dt, left, right, jumpPressed, shoot);
        render(window, font);
    }

    return 0;
}
