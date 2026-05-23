#pragma once
#include "Scene.h"
#include "GameTypes.h"
#include "B3DTypes.h"
#include "NetCommon.h"
#include "Countdown.h"
#include <map>
#include <string>

class NetBattle3DScene final : public Scene
{
    Mode3D mode_;
    bool isHost_;
    double boxX_{ 1200 };
    double boxY_{ 720 };
    double boxZ_{ 1200 };
    std::vector<Snake3D> snakes_;
    std::vector<Food3D> foods_;
    std::vector<Vec3> rings_;
    std::vector<PortalPair3D> portals_;
    double elapsed_{};
    double portalFoodTimer_{};
    bool done_{};
    bool won_{};
    bool committed_{};
    std::wstring msg_;
    bool firstPerson_{};
    double camYaw_{};
    double camPitch_{};
    Vec3 camPos_{};
    Vec3 camFocus_{};
    Vec3 camFwd_{ 1,0,0 };
    Vec3 camRight_{ 0,0,1 };
    Vec3 camUp_{ 0,1,0 };
    int localIdx_{ -1 };
    int numHumans_{ 2 };
    std::map<std::string, int> nameToIdx_;
    std::vector<std::string> snakeNetNames_;
    bool spectating_{};
    std::vector<bool> playerDied_;
    double broadcastTimer_{};
    Countdown countdown_;
    RECT resultBackRc_{};
    bool resultInited_{};
    bool mouseReleased_{};
    struct Proj
    {
        bool ok{};
        double x{};
        double y{};
        double scale{};
        double depth{};
    };
    static constexpr double NORMAL_SPEED = 175;
    static constexpr double BOOST_SPEED = 330;
    static constexpr double RING_BOOST_MUL = 1.65;
    static constexpr double RING_BOOST_DUR = 2.5;
    static constexpr double PORTAL_TRIG_R = 60;
    static constexpr double BROADCAST_INTERVAL = 0.045;
    double clientSendTimer_{ 0 };
    bool skinSent_{ false };
    SkinDef cachedSkin_;
    double myDeathTime_{ -1 };

public:
    explicit NetBattle3DScene(Mode3D m, bool host);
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
    void serializeState(BinWriter&) const;
    void deserializeState(BinReader&);

    int isize() const
    {
        return (int)snakes_.size();
    }
    Vec3 wUp() const
    {
        return { 0, 1, 0 };
    }
    Vec3 randPos(double m = 150) const;
    Snake3D* mySnake();
    const Snake3D* mySnake() const;
    int aliveCount() const;
    int myRank() const;
    double radFromScore(const Snake3D&) const;
    int wantSegs(const Snake3D&) const;
    void syncShape(Snake3D&);
    void addScore(Snake3D&, double);
    Vec3 trailPointAt(const std::deque<TrailPt3D>&, double) const;
    void rebuildBodyFromTrail(Snake3D&);
    void trimTrail(Snake3D&);
    void clampToBox(Snake3D&);
    void moveSnake(Snake3D&, double);
    void applyPortals();
    void applyRings();
    void applyPortalFood(double);
    void applyMode(double);
    Vec3 boundaryF(const Vec3&) const;
    void updateAI(int, double);
    void addSmallFood();
    void addBigFood(const Vec3&);
    void addSmallFoodAt(const Vec3&);
    void maintainFoods();
    void consumeFoods();
    void killSnake(int, int);
    void handleCollisions();
    void generatePortals();
    Snake3D makeSnake(const std::wstring&, bool, Mind3D, COLORREF, double, double, double, double);
    std::vector<BotSpec3D> botPool() const;
    void rebuildCamBasis();
    void updateCamLook(App&);
    void updateCamPlace(const Snake3D&, double);
    Proj project(const Vec3&) const;
    void drawWorld() const;
    void drawMiniMap() const;
    void drawHUD() const;
    void drawResult() const;
};
