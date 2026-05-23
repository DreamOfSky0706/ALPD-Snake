#pragma once
#include "Scene.h"
#include "GameTypes.h"
#include "B3DTypes.h"
#include "Countdown.h"

class Battle3DScene final : public Scene
{
    struct Proj
    {
        bool ok{};
        double x{};
        double y{};
        double scale{};
        double depth{};
    };
    struct PortalView
    {
        Vec3 eye;
        Vec3 fwd;
        Vec3 right;
        Vec3 up;
    };

    Countdown countdown_;
    Mode3D mode;
    bool firstPerson{ false };
    double boxX{ 1200 };
    double boxY{ 720 };
    double boxZ{ 1200 };
    std::vector<Snake3D> snakes;
    std::vector<Food3D> foods;
    std::vector<Vec3> rings;
    std::vector<PortalPair3D> portals;
    double portalFoodTimer{};
    double elapsed{};
    bool done{};
    bool won{};
    bool committed{};
    std::wstring msg;
    double camYaw{};
    double camPitch{};
    Vec3 camPos{};
    Vec3 camFocus{};
    Vec3 camFwd{ 1,0,0 };
    Vec3 camRight{ 0,0,1 };
    Vec3 camUp{ 0,1,0 };
    double reinforceTimer{};
    int reinforceSerial{};
    RECT retryRc_{};
    RECT menuRc_{};
    bool resultInited_{};
    bool mouseReleased_{};
    bool paused_{};
    bool needRecapture_{};
    RECT pauseContinueRc_{};
    RECT pauseReturnRc_{};

    static constexpr double NORMAL_SPEED = 175.0;
    static constexpr double BOOST_SPEED = 330.0;
    static constexpr double RING_BOOST_MUL = 1.75;
    static constexpr double RING_BOOST_DUR = 3.0;
    static constexpr double PORTAL_TRIG_R = 60.0;
    static constexpr double PORTAL_VIS_R = 72.0;
    double timeLimit = 180.0;

public:
    explicit Battle3DScene(Mode3D m);
    void onEnter(App& app)override;
    void onExit(App& app)override;
    void update(App& app, double dt)override;
    void render(App& app)override;

    int isize()const;
    Vec3 wUp()const;
    Vec3 randPos(double m = 150)const;
    double radFromScore(const Snake3D& s)const;
    int wantSegs(const Snake3D& s)const;
    void syncShape(Snake3D& s);
    void addScore(Snake3D& s, double d);
    Snake3D* playerSnake();
    const Snake3D* playerSnake()const;
    int aliveCount()const;
    int playerRank()const;
    int chooseBrain(Mind3D m)const;
    std::vector<BotSpec3D> botPool()const;
    Vec3 trailPointAt(const std::deque<TrailPt3D>& trail, double dist)const;
    void rebuildBodyFromTrail(Snake3D& s);
    void trimTrail(Snake3D& s);
    void clampToBox(Snake3D& s);
    void moveSnake(Snake3D& s, double dt);
    void applyPortals();
    Vec3 portalRoute(const Vec3& from, const Vec3& tgt)const;
    void generatePortals();
    Vec3 boundaryF(const Vec3& h)const;
    void updatePlayer(App& app, Snake3D& p, double dt);
    void updateAI(int index, double dt);
    Tactic3D chooseTactic(const Snake3D& s, int pi, double pd, int ti, double td, double bm, bool hb)const;
    Vec3 modeObj(int idx)const;
    bool canPlace(const Vec3& p, double minD, bool keepAway)const;
    Vec3 findSpawn(bool reinf, Vec3& iDir)const;
    Snake3D makeSnake(const std::wstring& name, bool player, Mind3D mind, COLORREF baseCol, double aggr, double caut, double gre, double objBias, bool reinf = false);
    void initGame();
    void spawnReinf();
    void addSmallFood();
    void addSmallFoodAt(const Vec3& p);
    void addBigFood(const Vec3& p);
    void maintainFoods();
    void consumeFoods();
    void killSnake(int idx, int killer);
    double colRadius(const Snake3D& h, const Snake3D& b)const;
    void handleCollisions();
    void applyMode(double dt);
    void applyRings();
    void applyPortalFood(double dt);
    void rebuildCamBasis();
    void updateCamLook(App& app);
    void updateCamPlace(const Snake3D& p, double dt);
    Proj project(const Vec3& p)const;
    PortalView buildPortalView(const Vec3& ep, const Vec3& en)const;
    Proj projectFrom(const Vec3& wp, const PortalView& pv, double pr)const;
    void drawPortalContent(int cx, int cy, int r, const Vec3& ep, const Vec3& en)const;
    void drawWorld()const;
    void drawMiniMap()const;
    void drawHUD()const;
    void drawResult()const;
};