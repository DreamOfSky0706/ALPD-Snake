#include "B3DScene.h"
#include "SnakeNames.h"

std::vector<BotSpec3D> Battle3DScene::botPool()const
{
    return{
    {L"游荡",Mind3D::Timid,RGB(80,170,255),0.72,1.80,1.00,0.58},
    {L"猛攻",Mind3D::Berserker,RGB(255,110,88),2.00,0.78,0.42,0.68},
    {L"拦截",Mind3D::Cutoff,RGB(255,155,68),1.58,0.95,0.58,0.88},
    {L"包抄",Mind3D::Encircler,RGB(238,178,58),1.48,1.00,0.52,0.98},
    {L"拾荒",Mind3D::Scavenger,RGB(178,118,255),0.82,1.08,1.98,0.58},
    {L"守区",Mind3D::Territorial,RGB(118,208,228),1.12,1.22,0.78,1.92},
    {L"伏击",Mind3D::Ambusher,RGB(255,118,178),1.58,1.00,0.68,1.18},
    {L"追击",Mind3D::Berserker,RGB(255,138,118),1.78,0.85,0.38,0.78},
    {L"封路",Mind3D::Cutoff,RGB(208,118,58),1.48,1.00,0.62,0.98},
    {L"巡逻",Mind3D::Territorial,RGB(118,198,138),1.02,1.18,0.78,1.98},
    {L"偷袭",Mind3D::Ambusher,RGB(228,128,198),1.50,1.05,0.62,1.10},
    {L"绕圈",Mind3D::Encircler,RGB(218,188,78),1.42,1.02,0.50,0.95} };
}

double Battle3DScene::radFromScore(const Snake3D& s)const
{
    return clampv(12.0 + std::sqrt(std::max(0.0, s.score)) * 0.60 + (s.player ? 0.5 : 0.0), 13.0, 20.0);
}

int Battle3DScene::wantSegs(const Snake3D& s)const
{
    return clampv((int)(10 + s.score * 0.60), 10, 220);
}

void Battle3DScene::syncShape(Snake3D& s)
{
    s.score = std::max(0.0, s.score);
    s.mass = 20 + s.score * 0.55;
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

void Battle3DScene::addScore(Snake3D& s, double d)
{
    s.score = std::max(0.0, s.score + d);
    syncShape(s);
}

int Battle3DScene::chooseBrain(Mind3D m)const
{
    double r = Rand01();
    if (m == Mind3D::Cutoff || m == Mind3D::Encircler || m == Mind3D::Ambusher)
    {
        return r < 0.50 ? 2 : (r < 0.88 ? 1 : 0);
    }
    if (m == Mind3D::Territorial)
    {
        return r < 0.40 ? 2 : (r < 0.80 ? 1 : 0);
    }
    return r < 0.30 ? 2 : (r < 0.68 ? 1 : 0);
}

void Battle3DScene::generatePortals()
{
    portals.clear();
    int count = RandInt(2, 4);
    for (int i = 0; i < count; ++i)
    {
        for (int att = 0; att < 500; ++att)
        {
            Vec3 a = randPos(200);
            Vec3 b = randPos(200);
            if (std::sqrt(DistSq(a, b)) < 600)
            {
                continue;
            }
            bool ok = true;
            for (const auto& pp : portals)
            {
                if (std::sqrt(DistSq(a, pp.a)) < 350 || std::sqrt(DistSq(a, pp.b)) < 350 || std::sqrt(DistSq(b, pp.a)) < 350 || std::sqrt(DistSq(b, pp.b)) < 350)
                {
                    ok = false;
                    break;
                }
            }
            if (ok)
            {
                portals.push_back({ a,b,(b - a).normalized(),(a - b).normalized(),i });
                break;
            }
        }
    }
}

bool Battle3DScene::canPlace(const Vec3& p, double minD, bool keepAway)const
{
    if (std::abs(p.x) > boxX - 80 || std::abs(p.y) > boxY - 80 || std::abs(p.z) > boxZ - 80)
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
        const Snake3D* pl = playerSnake();
        if (pl && DistSq(p, pl->body[0]) < 560 * 560)
        {
            return false;
        }
    }
    return true;
}

Vec3 Battle3DScene::findSpawn(bool reinf, Vec3& iDir)const
{
    for (int att = 0; att < 4000; ++att)
    {
        Vec3 pos;
        if (reinf)
        {
            int f = RandInt(0, 5);
            if (f == 0)
            {
                pos = Vec3(-boxX + 100, RandRange(-boxY * 0.5, boxY * 0.5), RandRange(-boxZ * 0.65, boxZ * 0.65));
            }
            else if (f == 1)
            {
                pos = Vec3(boxX - 100, RandRange(-boxY * 0.5, boxY * 0.5), RandRange(-boxZ * 0.65, boxZ * 0.65));
            }
            else if (f == 2)
            {
                pos = Vec3(RandRange(-boxX * 0.65, boxX * 0.65), -boxY + 100, RandRange(-boxZ * 0.65, boxZ * 0.65));
            }
            else if (f == 3)
            {
                pos = Vec3(RandRange(-boxX * 0.65, boxX * 0.65), boxY - 100, RandRange(-boxZ * 0.65, boxZ * 0.65));
            }
            else if (f == 4)
            {
                pos = Vec3(RandRange(-boxX * 0.65, boxX * 0.65), RandRange(-boxY * 0.5, boxY * 0.5), -boxZ + 100);
            }
            else
            {
                pos = Vec3(RandRange(-boxX * 0.65, boxX * 0.65), RandRange(-boxY * 0.5, boxY * 0.5), boxZ - 100);
            }
            iDir = (Vec3() - pos + Vec3(RandRange(-100, 100), RandRange(-70, 70), RandRange(-100, 100))).normalized();
        }
        else
        {
            double ang = RandRange(0, TWO_PI);
            double rr = RandRange(500, 950);
            pos = Vec3(std::cos(ang) * rr, RandRange(-boxY * 0.45, boxY * 0.45), std::sin(ang) * rr);
            iDir = (Vec3() - pos + Vec3(RandRange(-120, 120), RandRange(-60, 60), RandRange(-120, 120))).normalized();
        }
        if (iDir.lengthSq() < 1e-8)
        {
            iDir = Vec3(1, 0, 0);
        }
        if (canPlace(pos, reinf ? 350 : 320, true))
        {
            return pos;
        }
    }
    iDir = Vec3(-1, 0, 0);
    return Vec3(700, 0, 0);
}

Snake3D Battle3DScene::makeSnake(const std::wstring& name, bool player, Mind3D mind, COLORREF baseCol, double aggr, double caut, double gre, double objBias, bool reinf)
{
    Snake3D s;
    s.name = name;
    s.player = player;
    s.mind = mind;
    s.aggression = aggr;
    s.caution = caut;
    s.greed = gre;
    s.objBias = objBias;
    s.score = player ? 20 : RandRange(16, 30);
    s.tacticTimer = RandRange(0.6, 1.4);
    s.altBias = RandRange(-200, 200);
    s.styleSeed = RandRange(0, TWO_PI);
    s.orbitSign = RandInt(0, 1) == 0 ? -1 : 1;
    s.mistakeTimer = RandRange(5, 14);
    s.allyTimer = RandRange(5, 15);
    s.ringBoostTimer = 0;
    s.brainLevel = player ? 3 : chooseBrain(mind);
    if (player)
    {
        s.skin = { baseCol,BlendColor(baseCol,RGB(0,0,0),0.4),SkinPattern::Solid };
    }
    else
    {
        s.skin = RandomSkin();
    }
    syncShape(s);
    Vec3 pos;
    Vec3 dir;
    if (player)
    {
        pos = Vec3();
        dir = Vec3(1, 0, 0);
    }
    else
    {
        pos = findSpawn(reinf, dir);
    }
    s.dir = dir.normalized();
    s.desiredDir = s.dir;
    s.wanderTarget = pos;
    s.wanderTimer = RandRange(0.9, 2.0);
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

void Battle3DScene::spawnReinf()
{
    auto pool = botPool();
    const auto& sp = pool[RandInt(0, (int)pool.size() - 1)];
    std::wstring bname = SnakeNames::Generate();
    COLORREF col = sp.baseCol;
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
    Snake3D s = makeSnake(bname, false, sp.mind, col, aggr, caut, gre, obj, true);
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

void Battle3DScene::addSmallFood()
{
    Food3D f;
    f.big = false;
    f.radius = RandRange(3.5, 6.0);
    f.value = 1.0 + (f.radius - 3.5) / 2.5 * 2.0;
    f.value = (int)(f.value * 10) / 10.0;
    f.pos = randPos(55);
    f.color = RGB(95, 220, 255);
    foods.push_back(f);
}

void Battle3DScene::addSmallFoodAt(const Vec3& p)
{
    Food3D f;
    f.big = false;
    f.radius = RandRange(3.5, 6.0);
    f.value = 1.0 + (f.radius - 3.5) / 2.5 * 2.0;
    f.value = (int)(f.value * 10) / 10.0;
    f.pos = p + Vec3(RandRange(-18, 18), RandRange(-18, 18), RandRange(-18, 18));
    f.pos.x = clampv(f.pos.x, -boxX + 30.0, boxX - 30.0);
    f.pos.y = clampv(f.pos.y, -boxY + 30.0, boxY - 30.0);
    f.pos.z = clampv(f.pos.z, -boxZ + 30.0, boxZ - 30.0);
    f.color = RGB(95, 220, 255);
    foods.push_back(f);
}

void Battle3DScene::addBigFood(const Vec3& p)
{
    Food3D f;
    f.big = true;
    f.radius = 10;
    f.value = 8;
    f.pos = p + Vec3(RandRange(-8, 8), RandRange(-8, 8), RandRange(-8, 8));
    f.pos.x = clampv(f.pos.x, -boxX + 30.0, boxX - 30.0);
    f.pos.y = clampv(f.pos.y, -boxY + 30.0, boxY - 30.0);
    f.pos.z = clampv(f.pos.z, -boxZ + 30.0, boxZ - 30.0);
    f.color = RGB(255, 188, 60);
    foods.push_back(f);
}

void Battle3DScene::maintainFoods()
{
    int sm = 0;
    for (const auto& f : foods)
    {
        if (!f.big)
        {
            ++sm;
        }
    }
    int tgt = 160 + aliveCount() * 10;
    while (sm < tgt)
    {
        addSmallFood();
        ++sm;
    }
}

void Battle3DScene::consumeFoods()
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
            double rr = s.radius + foods[i].radius + 8 + (s.player ? 8 : 3);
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

void Battle3DScene::killSnake(int idx, int killer)
{
    if (idx < 0 || idx >= isize())
    {
        return;
    }
    Snake3D& s = snakes[idx];
    if (!s.alive)
    {
        return;
    }
    s.alive = false;
    if (killer >= 0 && killer < isize() && killer != idx)
    {
        snakes[killer].kills++;
        addScore(snakes[killer], 6);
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

double Battle3DScene::colRadius(const Snake3D& h, const Snake3D& b)const
{
    double rr = h.radius * 0.88 + b.radius * 0.72;
    if (h.player && !b.player)
    {
        rr *= 0.80;
    }
    else if (!h.player && b.player)
    {
        rr *= 1.24;
    }
    return rr;
}

void Battle3DScene::handleCollisions()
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
                double rr = colRadius(snakes[i], snakes[j]);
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

void Battle3DScene::initGame()
{
    mouseReleased_ = false;
    snakes.clear();
    foods.clear();
    rings.clear();
    portals.clear();
    elapsed = 0;
    done = false;
    won = false;
    committed = false;
    msg.clear();
    reinforceSerial = 0;
    portalFoodTimer = 0;
    firstPerson = false;
    resultInited_ = false;
    snakes.push_back(makeSnake(L"玩家", true, Mind3D::Player, RGB(70, 230, 120), 1, 1, 1, 1));
    auto pool = botPool();
    std::shuffle(pool.begin(), pool.end(), GlobalRng());
    int total = RandInt(7, 10);
    int botN = std::min((int)pool.size(), total - 1);
    auto snakeNames = SnakeNames::GenerateUnique(botN + 2);
    int nameIdx = 0;
    for (int i = 0; i < botN; ++i)
    {
        const auto& sp = pool[i % pool.size()];
        std::wstring bname = (nameIdx < (int)snakeNames.size()) ? snakeNames[nameIdx++] : SnakeNames::Generate();
        COLORREF col = sp.baseCol;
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
        Snake3D s = makeSnake(bname, false, sp.mind, col, aggr, caut, gre, obj);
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
    for (int i = 0; i < 200; ++i)
    {
        addSmallFood();
    }
    if (mode == Mode3D::Rings)
    {
        for (int i = 0; i < 6; ++i)
        {
            rings.push_back(randPos(220));
        }
    }
    if (mode == Mode3D::Portal)
    {
        generatePortals();
    }
    reinforceTimer = RandRange(26, 42);
    Snake3D* p = playerSnake();
    if (p)
    {
        camYaw = std::atan2(p->dir.z, p->dir.x);
        camPitch = std::asin(clampv(p->dir.y, -1.0, 1.0));
        rebuildCamBasis();
        camFocus = p->body[0] + Vec3(0, p->radius * 0.35, 0);
        camPos = camFocus - camFwd * 300;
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
