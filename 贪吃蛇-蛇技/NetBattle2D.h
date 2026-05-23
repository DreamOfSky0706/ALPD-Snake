#pragma once
#include "Scene.h"
#include "GameTypes.h"
#include "B2DTypes.h"
#include "NetCommon.h"
#include "Countdown.h"
#include <map>
#include <string>

class NetBattle2DScene final : public Scene
{
    Mode2D mode_;
    bool isHost_;
    double worldW_{ 6400 };
    double worldH_{ 4600 };
    std::vector<Snake2D> snakes_;
    std::vector<Food2D> foods_;
    Vec2 camera_;
    double elapsed_{};
    bool done_{};
    bool won_{};
    bool committed_{};
    std::wstring msg_;

    int localIdx_{ -1 };
    int numHumans_{ 2 };
    std::map<std::string, int> nameToIdx_;
    std::vector<std::string> snakeNetNames_;
    bool spectating_{};
    std::vector<bool> playerDied_;

    double stormRadius_{};
    double stormMinRadius_{};
    Vec2 stormCenter_{};
    Vec2 stormNextCenter_{};
    int stormPhase_{};
    double stormPhaseTimer_{};
    bool stormPaused_{};
    double stormNextRadius_{};

    std::vector<Vec2> beacons_;
    double beaconTimer_{ 180 };
    std::vector<PortalPair2D> portals_;
    double portalFoodTimer_{};
    double fogBaseRadius_{ 640 };
    std::vector<GravWell2D> gravWells_;
    double fogStormRadius_{};
    double fogStormMinRadius_{};
    Vec2 fogStormCenter_{};
    Vec2 fogStormNextCenter_{};
    int fogStormPhase_{};
    double fogStormPhaseTimer_{};
    bool fogStormPaused_{};
    double fogStormNextRadius_{};

    double reinforceTimer_{};
    int reinforceSerial_{};
    double broadcastTimer_{};
    Countdown countdown_;
    RECT resultBackRc_{};
    bool resultInited_{};

    static constexpr double NORMAL_SPEED = 172;
    static constexpr double BOOST_SPEED = 330;
    static constexpr double BROADCAST_INTERVAL = 0.045;

    double myDeathTime_{ -1 };

    double gravFoodTimer_{ 0 };
    double clientSendTimer_{ 0 };
    bool skinSent_{ false };
    SkinDef cachedSkin_;
public:
    explicit NetBattle2DScene(Mode2D m, bool host);
    void onEnter(App&) override;
    void onExit(App&) override;
    void update(App&, double dt) override;
    void render(App&) override;

private:
    void hostInit();
    void hostUpdate(App&, double dt);
    void hostBroadcastState();
    void hostProcessRemoteInput(const char* data, uint32_t len, const std::string& sender);
    void clientUpdate(App&, double dt);
    void clientApplyState(const char*, uint32_t);
    void drainMessages();

    Vec2 wCenter() const
    {
        return { worldW_ * 0.5, worldH_ * 0.5 };
    }
    Vec2 toScr(const Vec2& p) const;
    bool onScr(const Vec2& p, double m = 30) const;
    int isize() const
    {
        return (int)snakes_.size();
    }
    Snake2D* mySnake();
    const Snake2D* mySnake() const;
    int aliveCount() const;
    int myRank() const;
    Vec2 randPos(double m = 80) const;
    double radFromScore(const Snake2D&) const;
    int wantSegs(const Snake2D&) const;
    void syncShape(Snake2D&);
    void addScore(Snake2D&, double);
    Vec2 trailPointAt(const std::deque<TrailPt2D>&, double) const;
    void rebuildBodyFromTrail(Snake2D&);
    void trimTrail(Snake2D&);
    void clampToWorld(Snake2D&);
    void moveSnake(Snake2D&, double);
    void applyPortals();
    Vec2 portalRoute(const Vec2&, const Vec2&) const;
    void addSmallFood();
    void addSmallFoodAt(const Vec2&);
    void addBigFood(const Vec2&);
    void maintainFoods();
    void consumeFoods();
    void killSnake(int, int);
    void handleCollisions();
    Vec2 boundaryForce(const Vec2&) const;
    void updateAI(int, double);
    Vec2 modeObjective(int) const;
    void applyMode(double);
    void planNextCircle();
    void applyStorm(double);
    void planFogNextCircle();
    void applyFogStorm(double);
    void applyBeacon(double);
    void applyPortalFood(double);
    void applyFog(double);
    void applyGravity(double);
    void serializeState(BinWriter&) const;
    void deserializeState(BinReader&);
    void drawWorld() const;
    void drawMiniMap() const;
    void drawHUD() const;
    void drawResult() const;
    int chooseBrain(Mind2D) const;
    std::vector<BotSpec2D> botPool() const;
    void generatePortals();
    bool canPlace(const Vec2&, double, bool) const;
    Vec2 findSpawn(bool, Vec2&) const;
    Snake2D makeSnake(const std::wstring&, bool, Mind2D, COLORREF, double, double, double, double, bool = false);
    void spawnReinf();
};
