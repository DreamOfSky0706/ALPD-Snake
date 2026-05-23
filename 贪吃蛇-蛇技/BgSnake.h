#pragma once
#include "Common.h"
#include "Vec.h"
#include "MathUtils.h"
#include "GameTypes.h"

class BgSnake
{
    int cellSize{ 20 };
    int cols{ 48 };
    int rows{ 32 };
    int offX{};
    int offY{};
    std::vector<Vec2> body;
    Vec2 dir{ 1,0 };
    Vec2 food{};
    std::vector<Vec2> walls;
    double moveTimer{};
    double moveInterval{ 0.055 };
    SkinDef skin;
    bool inited{ false };

    bool isWall(int gx, int gy) const;
    bool isBody(int gx, int gy) const;
    bool isFree(int gx, int gy) const;
    void placeFood();
    void respawn();
public:
    void ensureInit();
    void update(double dt);
    void draw() const;
};

BgSnake& GetBgSnake();
