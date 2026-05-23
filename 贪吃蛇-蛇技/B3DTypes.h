#pragma once
#include "Common.h"
#include "Vec.h"
#include "GameTypes.h"
#include <deque>

enum class Mind3D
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

enum class Tactic3D
{
    Forage,
    Flee,
    Pursue,
    Cutoff,
    Orbit,
    Ambush,
    Dive,
    Rise,
    Hold,
    Spiral
};

struct TrailPt3D
{
    Vec3 pos;
    bool jump{};
};

struct Food3D
{
    Vec3 pos;
    bool big{};
    double radius{};
    double value{};
    COLORREF color{};
};

struct PortalPair3D
{
    Vec3 a;
    Vec3 b;
    Vec3 aNorm;
    Vec3 bNorm;
    int colorIdx;
};

struct Snake3D
{
    std::wstring name;
    Mind3D mind{};
    bool player{};
    bool alive{ true };
    SkinDef skin{};
    std::vector<Vec3> body;
    std::deque<TrailPt3D> trail;
    Vec3 dir{ 1,0,0 };
    Vec3 desiredDir{ 1,0,0 };
    Vec3 wanderTarget{};
    double wanderTimer{};
    int orbitSign{ 1 };
    double radius{ 14 };
    double spacing{ 14 };
    double score{ 20 };
    double mass{ 26 };
    bool boosting{};
    int kills{};
    double aggression{ 1 };
    double caution{ 1 };
    double greed{ 1 };
    double objBias{ 1 };
    Tactic3D tactic{ Tactic3D::Forage };
    double tacticTimer{};
    double altBias{};
    double styleSeed{};
    double ringBoostTimer{};
    int brainLevel{};
    int allyWith{ -1 };
    double allyTimer{};
    double mistakeTimer{};
    bool inMistake{};
    double mistakeDur{};
    Vec3 mistakeDir{};
    double baitDetectCd{};
    double portalCooldown{};
};

struct BotSpec3D
{
    const wchar_t* name;
    Mind3D mind;
    COLORREF baseCol;
    double aggr;
    double caut;
    double greed;
    double objBias;
};