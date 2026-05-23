#pragma once
#include "Scene.h"
#include "GameTypes.h"
#include "Countdown.h"

class ClassicScene final : public Scene
{
    int diff;
    int cellSize{ 28 };
    int cols{ 32 };
    int rows{ 24 };
    int offX{};
    int offY{};
    std::vector<Vec2> body;
    Vec2 dir{ 1,0 };
    Vec2 nextDir{ 1,0 };
    int score{};
    int target{};
    int lives{ 3 };
    double moveInterval{};
    double moveTimer{};
    double elapsed{};
    double invincibleTimer{};
    bool gameOver{};
    bool won{};
    bool committed{};
    SkinDef skin;
    std::vector<Vec2> foods;
    std::vector<Vec2> walls;
    int batchMin{ 3 };
    int batchMax{ 5 };
    bool deadBecomesWall{ false };
    Countdown countdown_;
    RECT retryRc{};
    RECT menuRc{};
    bool resultInited{};
    bool paused_{};
    RECT pauseContinueRc_{};
    RECT pauseReturnRc_{};
    static constexpr double INVINCIBLE_DUR = 2.0;

public:
    explicit ClassicScene(int d);
    void onEnter(App&)override;
    void onExit(App&)override
    {
    }
    void update(App&, double dt)override;
    void render(App&)override;

private:
    void initGame();
    bool isFree(int gx, int gy)const;
    bool isWall(int gx, int gy)const;
    void placeFoodBatch();
    void resetSnake();
    void drawGrid()const;
    bool isSafeFoodPos(int fx, int fy) const;
    void validateFoods();
};