#include "B2DScene.h"
#include "SnakeNames.h"

std::vector<BotSpec2D> Battle2DScene::botPool()const
{
    return{
    {L"躲闪",Mind2D::Timid,RGB(80,170,255),0.70,1.80,1.00,0.55},
    {L"冲锋",Mind2D::Berserker,RGB(255,110,88),2.00,0.75,0.40,0.65},
    {L"拦截",Mind2D::Cutoff,RGB(255,155,68),1.60,0.95,0.55,0.85},
    {L"包抄",Mind2D::Encircler,RGB(238,178,58),1.50,1.00,0.50,0.95},
    {L"拾荒",Mind2D::Scavenger,RGB(178,118,255),0.80,1.10,2.00,0.55},
    {L"守区",Mind2D::Territorial,RGB(118,208,228),1.15,1.25,0.75,1.95},
    {L"伏击",Mind2D::Ambusher,RGB(255,118,178),1.60,1.00,0.65,1.15},
    {L"封路",Mind2D::Cutoff,RGB(208,118,58),1.50,1.00,0.60,0.95},
    {L"圈地",Mind2D::Territorial,RGB(118,198,138),1.05,1.18,0.78,2.00},
    {L"清扫",Mind2D::Scavenger,RGB(168,138,255),0.78,1.05,2.10,0.48},
    {L"猛攻",Mind2D::Berserker,RGB(255,88,88),1.90,0.80,0.45,0.70},
    {L"绕圈",Mind2D::Encircler,RGB(218,188,68),1.40,1.05,0.48,1.00},
    {L"潜伏",Mind2D::Ambusher,RGB(228,108,188),1.55,1.02,0.60,1.20} };
}

double Battle2DScene::radFromScore(const Snake2D& s)const
{
    return clampv(10.0 + std::sqrt(std::max(0.0, s.score)) * 0.65 + (s.player ? 0.5 : 0.0), 10.5, 18.0);
}

int Battle2DScene::wantSegs(const Snake2D& s) const
{
    return clampv((int)(10 + s.score * 0.65), 10, 260);
}

void Battle2DScene::syncShape(Snake2D& s)
{
    s.score = std::max(0.0, s.score);
    s.mass = 18 + s.score * 0.6;
    s.radius = radFromScore(s);
    s.spacing = s.radius * 0.95;
    if (s.body.empty())
    {
        return;
    }
    int w = wantSegs(s);
    while ((int)s.body.size() < w)
    {
        s.body.push_back(s.body.back());
    }
    while ((int)s.body.size() > w)
    {
        s.body.pop_back();
    }
}

void Battle2DScene::addScore(Snake2D& s, double d)
{
    s.score = std::max(0.0, s.score + d);
    syncShape(s);
}

int Battle2DScene::chooseBrain(Mind2D m)const
{
    double r = Rand01();
    if (m == Mind2D::Cutoff || m == Mind2D::Encircler || m == Mind2D::Ambusher)
    {
        return r < 0.50 ? 2 : (r < 0.88 ? 1 : 0);
    }
    if (m == Mind2D::Territorial)
    {
        return r < 0.40 ? 2 : (r < 0.80 ? 1 : 0);
    }
    return r < 0.30 ? 2 : (r < 0.68 ? 1 : 0);
}

void Battle2DScene::generatePortals()
{
    portals.clear();
    int count = RandInt(2, 4);
    for (int i = 0; i < count; ++i)
    {
        for (int att = 0; att < 500; ++att)
        {
            Vec2 a(RandRange(worldW * 0.08, worldW * 0.92), RandRange(worldH * 0.08, worldH * 0.92));
            Vec2 b(RandRange(worldW * 0.08, worldW * 0.92), RandRange(worldH * 0.08, worldH * 0.92));
            if (std::sqrt(DistSq(a, b)) < worldW * 0.25)
            {
                continue;
            }
            bool ok = true;
            for (const auto& pp : portals)
            {
                if (std::sqrt(DistSq(a, pp.a)) < 400 || std::sqrt(DistSq(a, pp.b)) < 400 || std::sqrt(DistSq(b, pp.a)) < 400 || std::sqrt(DistSq(b, pp.b)) < 400)
                {
                    ok = false;
                    break;
                }
            }
            if (ok)
            {
                portals.push_back({ a,b,i });
                break;
            }
        }
    }
}

bool Battle2DScene::canPlace(const Vec2& p, double minD, bool keepAway)const
{
    if (p.x<100 || p.x>worldW - 100 || p.y<100 || p.y>worldH - 100)
    {
        return false;
    }
    for (const auto& s : snakes)
    {
        if (s.alive && DistSq(p, s.body[0]) < minD * minD)
        {
            return false;
        }
    }
    if (keepAway)
    {
        const Snake2D* pl = playerSnake();
        if (pl && DistSq(p, pl->body[0]) < 600 * 600)
        {
            return false;
        }
    }
    return true;
}

Vec2 Battle2DScene::findSpawn(bool reinf, Vec2& iDir)const
{
    for (int att = 0; att < 3000; ++att)
    {
        Vec2 pos;
        if (reinf)
        {
            int e = RandInt(0, 3);
            if (e == 0)
            {
                pos = Vec2(160, RandRange(260, worldH - 260));
                iDir = Vec2(1, RandRange(-0.4, 0.4)).normalized();
            }
            else if (e == 1)
            {
                pos = Vec2(worldW - 160, RandRange(260, worldH - 260));
                iDir = Vec2(-1, RandRange(-0.4, 0.4)).normalized();
            }
            else if (e == 2)
            {
                pos = Vec2(RandRange(260, worldW - 260), 160);
                iDir = Vec2(RandRange(-0.4, 0.4), 1).normalized();
            }
            else
            {
                pos = Vec2(RandRange(260, worldW - 260), worldH - 160);
                iDir = Vec2(RandRange(-0.4, 0.4), -1).normalized();
            }
        }
        else
        {
            pos = randPos(380);
            iDir = (wCenter() - pos + Vec2(RandRange(-180, 180), RandRange(-180, 180))).normalized();
        }
        if (iDir.lengthSq() < 1e-8)
        {
            iDir = FromAngle(RandRange(0, TWO_PI));
        }
        if (canPlace(pos, reinf ? 380 : 320, true))
        {
            return pos;
        }
    }
    iDir = FromAngle(RandRange(0, TWO_PI));
    return wCenter();
}

Snake2D Battle2DScene::makeSnake(const std::wstring& name, bool player, Mind2D mind, COLORREF baseCol, double aggr, double caut, double gre, double objBias, bool reinf)
{
    Snake2D s;
    s.name = name;
    s.player = player;
    s.mind = mind;
    s.aggression = aggr;
    s.caution = caut;
    s.greed = gre;
    s.objBias = objBias;
    s.score = player ? 18 : RandRange(14, 28);
    s.brainLevel = player ? 3 : chooseBrain(mind);
    s.mistakeTimer = RandRange(5, 14);
    s.allyTimer = RandRange(5, 15);
    if (player)
    {
        s.skin = { baseCol,BlendColor(baseCol,RGB(0,0,0),0.4),SkinPattern::Solid };
    }
    else
    {
        s.skin = RandomSkin();
    }
    syncShape(s);
    Vec2 pos;
    Vec2 dir;
    if (player)
    {
        pos = wCenter();
        dir = FromAngle(RandRange(0, TWO_PI));
    }
    else
    {
        pos = findSpawn(reinf, dir);
    }
    s.dir = dir.normalized();
    s.desiredDir = s.dir;
    s.wanderTarget = pos;
    s.wanderTimer = RandRange(0.9, 2.1);
    s.orbitSign = RandInt(0, 1) == 0 ? -1 : 1;
    int cnt = wantSegs(s);
    s.body.resize(cnt);
    for (int i = 0; i < cnt; ++i)
    {
        s.body[i] = pos - s.dir * (i * s.spacing);
    }
    s.trail.clear();
    for (int i = 0; i < cnt; ++i)
    {
        s.trail.push_back({ s.body[i],false });
    }
    return s;
}

void Battle2DScene::spawnReinf()
{
    auto pool = botPool();
    const auto& sp = pool[RandInt(0, (int)pool.size() - 1)];
    std::wstring bname = SnakeNames::Generate();
    COLORREF col = sp.baseColor;
    double aggr = sp.aggr;
    double caut = sp.caut;
    double gre = sp.greed;
    double obj = sp.objBias;
    int brain = -1;
    if (SnakeNames::IsSpecial(bname))
    {
        col = RGB(255, 215, 60);
        aggr = 2.0;
        caut = 2.0;
        gre = 2.0;
        obj = 1.5;
        brain = 4;
    }
    Snake2D s = makeSnake(bname, false, sp.mind, col, aggr, caut, gre, obj, true);
    if (brain >= 0)
    {
        s.brainLevel = brain;
    }
    if (SnakeNames::IsSpecial(bname))
    {
        s.skin = { RGB(255,215,60),RGB(200,160,30),SkinPattern::Gradient };
    }
    snakes.push_back(s);
    ++reinforceSerial;
}

void Battle2DScene::addSmallFood()
{
    Food2D f;
    f.big = false;
    f.radius = RandRange(2.5, 4.5);
    f.value = 1.0 + (f.radius - 2.5) / 2.0 * 2.0;
    f.value = (int)(f.value * 10) / 10.0;
    f.pos = randPos(40);
    f.color = RGB(90, 215, 255);
    foods.push_back(f);
}

void Battle2DScene::addSmallFoodAt(const Vec2& p)
{
    Food2D f;
    f.big = false;
    f.radius = RandRange(2.5, 4.5);
    f.value = 1.0 + (f.radius - 2.5) / 2.0 * 2.0;
    f.value = (int)(f.value * 10) / 10.0;
    f.pos = p + Vec2(RandRange(-18, 18), RandRange(-18, 18));
    f.pos.x = clampv(f.pos.x, 30.0, worldW - 30.0);
    f.pos.y = clampv(f.pos.y, 30.0, worldH - 30.0);
    f.color = RGB(100, 210, 255);
    foods.push_back(f);
}

void Battle2DScene::addBigFood(const Vec2& p)
{
    Food2D f;
    f.big = true;
    f.radius = 8.8;
    f.value = 8;
    f.pos = p + Vec2(RandRange(-8, 8), RandRange(-8, 8));
    f.pos.x = clampv(f.pos.x, 30.0, worldW - 30.0);
    f.pos.y = clampv(f.pos.y, 30.0, worldH - 30.0);
    f.color = RGB(255, 188, 60);
    foods.push_back(f);
}

void Battle2DScene::maintainFoods()
{
    int sm = 0;
    for (const auto& f : foods)
    {
        if (!f.big)
        {
            ++sm;
        }
    }
    int tgt = 220 + aliveCount() * 16 + (mode == Mode2D::Storm ? 50 : 0);
    while (sm < tgt)
    {
        addSmallFood();
        ++sm;
    }
}

void Battle2DScene::consumeFoods()
{
    for (int i = (int)foods.size() - 1; i >= 0; --i)
    {
        bool eaten = false;
        for (auto& s : snakes)
        {
            if (!s.alive)
            {
                continue;
            }
            double rr = s.radius + foods[i].radius + 2;
            if (DistSq(s.body[0], foods[i].pos) <= rr * rr)
            {
                addScore(s, foods[i].value);
                eaten = true;
                break;
            }
        }
        if (eaten)
        {
            foods.erase(foods.begin() + i);
        }
    }
}

void Battle2DScene::killSnake(int idx, int killer)
{
    if (idx < 0 || idx >= isize())
    {
        return;
    }
    Snake2D& s = snakes[idx];
    if (!s.alive)
    {
        return;
    }
    s.alive = false;
    if (killer >= 0 && killer < isize() && killer != idx)
    {
        snakes[killer].kills++;
        addScore(snakes[killer], (mode == Mode2D::Beacon) ? 20.0 : 6.0);
    }
    for (size_t i = 0; i < s.body.size(); i += 2)
    {
        addBigFood(s.body[i]);
    }
    for (int n = 0; n < 10; ++n)
    {
        addSmallFoodAt(s.body[0]);
    }
}

void Battle2DScene::handleCollisions()
{
    std::vector<int> deadBy(snakes.size(), -2);
    for (int i = 0; i < isize(); ++i)
    {
        if (!snakes[i].alive)
        {
            continue;
        }
        bool hit = false;
        for (int j = 0; j < isize(); ++j)
        {
            if (!snakes[j].alive || j == i)
            {
                continue;
            }
            for (size_t k = 0; k < snakes[j].body.size(); k += 2)
            {
                double rr = snakes[i].radius * 0.92 + snakes[j].radius * 0.78;
                if (DistSq(snakes[i].body[0], snakes[j].body[k]) <= rr * rr)
                {
                    deadBy[i] = j;
                    hit = true;
                    break;
                }
            }
            if (hit)
            {
                break;
            }
        }
    }
    for (int i = 0; i < isize(); ++i)
    {
        if (deadBy[i] != -2)
        {
            killSnake(i, deadBy[i]);
        }
    }
}

void Battle2DScene::initGame()
{
    snakes.clear();
    foods.clear();
    beacons.clear();
    gravWells.clear();
    portals.clear();
    elapsed = 0;
    done = false;
    won = false;
    committed = false;
    msg.clear();
    reinforceSerial = 0;
    portalFoodTimer = 0;
    resultInited_ = false;
    stormCenter = wCenter();
    stormNextCenter = wCenter();
    stormRadius = std::min(worldW, worldH) * 0.47;
    stormMinRadius = std::min(worldW, worldH) * 0.09;
    stormNextRadius = stormRadius;
    stormPhase = 0;
    stormPhaseTimer = 16.0;
    stormPaused = true;
    fogStormCenter = wCenter();
    fogStormNextCenter = wCenter();
    fogStormRadius = std::min(worldW, worldH) * 0.48;
    fogStormMinRadius = std::min(worldW, worldH) * 0.14;
    fogStormNextRadius = fogStormRadius;
    fogStormPhase = 0;
    fogStormPhaseTimer = 24.0;
    fogStormPaused = true;
    if (mode == Mode2D::Beacon)
    {
        beacons.push_back(Vec2(worldW * 0.50, worldH * 0.50));
        beacons.push_back(Vec2(worldW * 0.20, worldH * 0.30));
        beacons.push_back(Vec2(worldW * 0.80, worldH * 0.70));
        beacons.push_back(Vec2(worldW * 0.25, worldH * 0.75));
        beaconTimer = 180.0;
    }
    if (mode == Mode2D::Portal)
    {
        generatePortals();
    }
    if (mode == Mode2D::Gravity)
    {
        for (int i = 0; i < 5; ++i)
        {
            GravWell2D gw;
            gw.pos = Vec2(RandRange(worldW * 0.12, worldW * 0.88), RandRange(worldH * 0.12, worldH * 0.88));
            gw.strength = RandRange(130, 260);
            gw.radius = RandRange(400, 620);
            gravWells.push_back(gw);
        }
    }
    snakes.push_back(makeSnake(L"玩家", true, Mind2D::Player, RGB(70, 230, 120), 1, 1, 1, 1));
    auto pool = botPool();
    std::shuffle(pool.begin(), pool.end(), GlobalRng());
    int total = RandInt(10, 14);
    if (mode == Mode2D::Storm)
    {
        total = RandInt(12, 16);
    }
    if (mode == Mode2D::Beacon)
    {
        total = RandInt(11, 15);
    }
    int botN = std::min((int)pool.size(), total - 1);
    auto snakeNames = SnakeNames::GenerateUnique(botN + 2);
    int nameIdx = 0;
    for (int i = 0; i < botN; ++i)
    {
        const auto& sp = pool[i % pool.size()];
        std::wstring bname = (nameIdx < (int)snakeNames.size()) ? snakeNames[nameIdx++] : SnakeNames::Generate();
        COLORREF col = sp.baseColor;
        double aggr = sp.aggr;
        double caut = sp.caut;
        double gre = sp.greed;
        double obj = sp.objBias;
        int brain = -1;
        if (SnakeNames::IsSpecial(bname))
        {
            col = RGB(255, 215, 60);
            aggr = 2.0;
            caut = 2.0;
            gre = 2.0;
            obj = 1.5;
            brain = 4;
        }
        Snake2D s = makeSnake(bname, false, sp.mind, col, aggr, caut, gre, obj);
        if (brain >= 0)
        {
            s.brainLevel = brain;
        }
        if (SnakeNames::IsSpecial(bname))
        {
            s.skin = { RGB(255,215,60),RGB(200,160,30),SkinPattern::Gradient };
        }
        snakes.push_back(s);
    }
    for (int i = 0; i < 300; ++i)
    {
        addSmallFood();
    }
    if (mode == Mode2D::Storm)
    {
        for (int i = 0; i < 80; ++i)
        {
            Vec2 p = stormCenter + FromAngle(RandRange(0, TWO_PI)) * RandRange(0, stormRadius * 0.8);
            p.x = clampv(p.x, 40.0, worldW - 40.0);
            p.y = clampv(p.y, 40.0, worldH - 40.0);
            addSmallFoodAt(p);
        }
    }
    if (mode == Mode2D::Gravity)
    {
        for (const auto& gw : gravWells)
        {
            for (int i = 0; i < 8; ++i)
            {
                addBigFood(gw.pos + Vec2(RandRange(-60, 60), RandRange(-60, 60)));
            }
        }
    }
    if (mode == Mode2D::Fog)
    {
        planFogNextCircle();
    }
    if (mode == Mode2D::Storm)
    {
        planNextCircle();
    }
    reinforceTimer = RandRange(22, 36);
    Snake2D* p = playerSnake();
    if (p)
    {
        camera = p->body[0];
    }
    for (auto& sn : snakes)
    {
        if (sn.name == L"沈坚" && !sn.player)
        {
            sn.brainLevel = 5;
            sn.aggression = 3.0;
            sn.caution = 2.5;
            sn.greed = 3.0;
            sn.objBias = 2.0;
            sn.skin = { RGB(255, 215, 60), RGB(255, 215, 60), SkinPattern::Solid };
            sn.score = 28;
            syncShape(sn);
        }
    }
    for (auto& sn : snakes)
    {
        if (sn.player || sn.name == L"沈坚")
        {
            continue;
        }
        double roll = RandRange(0, 1);
        if (roll < 0.25)
        {
            sn.brainLevel = 0;
            sn.aggression *= 0.4;
            sn.caution *= 0.4;
            sn.greed *= 0.4;
        }
        else if (roll < 0.55)
        {
            sn.brainLevel = RandInt(1, 2);
        }
        else if (roll < 0.85)
        {
            sn.brainLevel = 3;
            sn.aggression *= 1.3;
            sn.greed *= 1.3;
        }
        else
        {
            sn.brainLevel = 4;
            sn.aggression *= 1.8;
            sn.caution *= 1.5;
            sn.greed *= 1.8;
        }
    }
}