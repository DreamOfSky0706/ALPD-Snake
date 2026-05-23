#pragma once
#include "Scene.h"
#include "NetCommon.h"
#include "GameTypes.h"
#include "Countdown.h"
#include <map>

class NetClassicScene final : public Scene
{
    int diff_;
    bool isHost_;
    int cellSize_{ 28 };
    int cols_{ 32 };
    int rows_{ 24 };
    int offX_{};
    int offY_{};

    struct ClassicSnake
    {
        std::vector<Vec2> body;
        Vec2 dir{ 1,0 };
        Vec2 nextDir{ 1,0 };
        int score{};
        bool dead{};
        double moveTimer{};
        SkinDef skin;
        std::wstring name;
        std::string netName;
        double invincibleTimer{};
        int lives{ 3 };
    };

    std::vector<ClassicSnake> players_;
    std::map<std::string, int> nameToIdx_;
    int localIdx_{ 0 };
    int numHumans_{ 2 };
    std::vector<Vec2> foods_;
    std::vector<Vec2> walls_;
    int batchMin_{ 3 };
    int batchMax_{ 5 };
    bool deadBecomesWall_{ false };
    int target_{};
    double moveInterval_{};
    double elapsed_{};
    bool gameOver_{};
    std::wstring resultMsg_;
    double broadcastTimer_{};
    bool committed_{};
    Countdown countdown_;
    RECT resultBackRc_{};
    bool resultInited_{};
    static constexpr double BROADCAST_INTERVAL = 0.05;
    static constexpr double INVINCIBLE_DUR = 2.0;
    double myDeathTime_{ -1 };
public:
    explicit NetClassicScene(int diff, bool host);
    void onEnter(App&) override;
    void onExit(App&) override
    {
    }
    void update(App&, double dt) override;
    void render(App&) override;

private:
    void initGame();
    bool isFree(int gx, int gy) const;
    bool isWall(int gx, int gy) const;
    void placeFoodBatch();
    void hostUpdate(App&, double dt);
    void clientUpdate(App&, double dt);
    void hostBroadcast();
    void drainMessages();
    void serializeState(BinWriter&) const;
    void deserializeState(BinReader&);
    void drawGrid() const;
    void resetSnake(ClassicSnake& sn);
};