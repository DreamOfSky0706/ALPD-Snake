#pragma once
#include "Common.h"
#include "Vec.h"
#include "GameTypes.h"
#include <deque>

enum class Mind2D
{
    Player,
    Timid,
    Berserker,
    Cutoff,
    Encircler,
    Scavenger,
    Territorial,
    Ambusher
};

struct TrailPt2D
{
    Vec2 pos;
    bool jump{};
};

struct Food2D
{
    Vec2 pos;
    bool big{};
    double radius{};
    double value{};
    COLORREF color{};
};

struct PortalPair2D
{
    Vec2 a;
    Vec2 b;
    int colorIdx;
};

struct GravWell2D
{
    Vec2 pos;
    double strength{};
    double radius{};
};

struct Snake2D
{
    std::wstring name;
    Mind2D mind{};
    bool player{};
    bool alive{ true };
    SkinDef skin{};
    std::vector<Vec2> body;
    std::deque<TrailPt2D> trail;
    Vec2 dir{ 1,0 };
    Vec2 desiredDir{ 1,0 };
    Vec2 wanderTarget{};
    double wanderTimer{};
    int orbitSign{ 1 };
    double radius{ 12 };
    double spacing{ 12 };
    double score{ 18 };
    double mass{ 26 };
    bool boosting{};
    bool anchor{};
    int kills{};
    double aggression{ 1 };
    double caution{ 1 };
    double greed{ 1 };
    double objBias{ 1 };
    int brainLevel{};
    int allyWith{ -1 };
    double allyTimer{};
    double mistakeTimer{};
    bool inMistake{};
    double mistakeDur{};
    Vec2 mistakeDir{};
    double baitDetectCd{};
    double lastPlayerAngle{};
    int playerUTurnCount{};
    double visionRadius{ 640 };
    double portalCooldown{};
    double phaseTimer = 0;
    int aiPhase = 0;
    int encircleTarget = -1;
    double mistakeCd = 0;
};

struct BotSpec2D
{
    const wchar_t* name;
    Mind2D mind;
    COLORREF baseColor;
    double aggr;
    double caut;
    double greed;
    double objBias;
};