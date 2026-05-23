#include "NetBattle3D.h"
#include "App.h"
#include "HUD.h"
#include "Overlay.h"
#include "DrawCore.h"
#include "NetClient.h"
#include "SnakeNames.h"

NetBattle3DScene::NetBattle3DScene(Mode3D m, bool host) : mode_(m), isHost_(host)
{
    if (isHost_)
    {
        hostInit();
    }
}

void NetBattle3DScene::onEnter(App& app)
{
    app.input().setRelativeMode(true);
    mouseReleased_ = false;
    cachedSkin_ = BuildSkin(app.save().skinPattern, app.save().skinPrimary, app.save().skinSecondary);
    if (isHost_ && localIdx_ >= 0 && localIdx_ < isize())
    {
        snakes_[localIdx_].skin = cachedSkin_;
    }
    skinSent_ = isHost_;
}

void NetBattle3DScene::onExit(App& app)
{
    app.input().setRelativeMode(false);
}

void NetBattle3DScene::update(App& app, double dt)
{
    NetClient::Get().pollMessages();
    if (done_ && !mouseReleased_)
    {
        app.input().setRelativeMode(false);
        mouseReleased_ = true;
    }
    if (done_ && resultInited_)
    {
        if (isHost_)
        {
            drainMessages();
            broadcastTimer_ += dt;
            if (broadcastTimer_ >= BROADCAST_INTERVAL)
            {
                broadcastTimer_ = 0;
                hostBroadcastState();
            }
        }
        else
        {
            std::string sender;
            std::vector<char> data;
            uint32_t len;
            while (NetClient::Get().popMessage(sender, data, len))
            {
                if (len >= 2 && (uint8_t)data[0] == NET_STATE)
                {
                    clientApplyState(data.data() + 1, len - 1);
                }
            }
        }
        if (app.input().pressed(VK_ESCAPE))
        {
            app.input().setRelativeMode(false);
            NetClient::Get().leaveRoom();
            app.openLobby();
            return;
        }
        Vec2 mp = app.input().mousePos();
        if (app.input().leftPressed() && PtInRect2(resultBackRc_, mp))
        {
            app.input().setRelativeMode(false);
            NetClient::Get().leaveRoom();
            app.openLobby();
            return;
        }
        return;
    }
    if (app.input().pressed('V'))
    {
        firstPerson_ = !firstPerson_;
    }
    if (!done_)
    {
        updateCamLook(app);
    }
    if (countdown_.isActive())
    {
        countdown_.update(dt);
        if (isHost_)
        {
            drainMessages();
            broadcastTimer_ += dt;
            if (broadcastTimer_ >= BROADCAST_INTERVAL)
            {
                broadcastTimer_ = 0;
                hostBroadcastState();
            }
        }
        else
        {
            std::string sender;
            std::vector<char> data;
            uint32_t len;
            while (NetClient::Get().popMessage(sender, data, len))
            {
                if (len >= 2 && (uint8_t)data[0] == NET_STATE)
                {
                    clientApplyState(data.data() + 1, len - 1);
                }
            }
        }
        return;
    }
    if (isHost_)
    {
        hostUpdate(app, dt);
    }
    else
    {
        clientUpdate(app, dt);
    }
}

void NetBattle3DScene::render(App& app)
{
    (void)app;
    drawWorld();
    drawMiniMap();
    drawHUD();
    if (done_)
    {
        drawResult();
        Vec2 mp = app.input().mousePos();
        DrawBtn(resultBackRc_, L"返回大厅", PtInRect2(resultBackRc_, mp), RGB(100, 165, 240), 22);
    }
    if (spectating_ && !done_)
    {
        HUD_TextCenter(VIEW_W / 2, 60, 26, RGB(255, 210, 80), L"观战中...");
    }
    countdown_.draw();
}

void NetBattle3DScene::drainMessages()
{
    std::string s;
    std::vector<char> d;
    uint32_t l;
    while (NetClient::Get().popMessage(s, d, l))
    {
    }
}

Vec3 NetBattle3DScene::randPos(double m) const
{
    return { RandRange(-boxX_ + m, boxX_ - m), RandRange(-boxY_ + m, boxY_ - m), RandRange(-boxZ_ + m, boxZ_ - m) };
}

Snake3D* NetBattle3DScene::mySnake()
{
    return (localIdx_ >= 0 && localIdx_ < isize()) ? &snakes_[localIdx_] : nullptr;
}

const Snake3D* NetBattle3DScene::mySnake() const
{
    return (localIdx_ >= 0 && localIdx_ < isize()) ? &snakes_[localIdx_] : nullptr;
}

int NetBattle3DScene::aliveCount() const
{
    int c = 0;
    for (const auto& s : snakes_)
    {
        if (s.alive)
        {
            ++c;
        }
    }
    return c;
}

int NetBattle3DScene::myRank() const
{
    const Snake3D* me = mySnake();
    if (!me)
    {
        return 0;
    }
    int r = 1;
    for (const auto& s : snakes_)
    {
        if (s.alive && &s != me && s.score > me->score)
        {
            ++r;
        }
    }
    return r;
}

double NetBattle3DScene::radFromScore(const Snake3D& s) const
{
    return clampv(12 + std::sqrt(std::max(0.0, s.score)) * 0.6, 13.0, 20.0);
}

int NetBattle3DScene::wantSegs(const Snake3D& s) const
{
    return clampv((int)(10 + s.score * 0.60), 10, 220);
}

void NetBattle3DScene::syncShape(Snake3D& s)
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

void NetBattle3DScene::addScore(Snake3D& s, double d)
{
    s.score = std::max(0.0, s.score + d);
    syncShape(s);
}

Vec3 NetBattle3DScene::trailPointAt(const std::deque<TrailPt3D>& trail, double td) const
{
    if (trail.empty())
    {
        return {};
    }
    double w2 = 0;
    for (size_t i = 0; i + 1 < trail.size(); ++i)
    {
        if (trail[i].jump)
        {
            continue;
        }
        double sl = (trail[i + 1].pos - trail[i].pos).length();
        if (w2 + sl >= td)
        {
            double rm = td - w2;
            double t = sl > 1e-9 ? rm / sl : 0;
            return Lerp(trail[i].pos, trail[i + 1].pos, clampv(t, 0.0, 1.0));
        }
        w2 += sl;
    }
    return trail.back().pos;
}

void NetBattle3DScene::rebuildBodyFromTrail(Snake3D& s)
{
    for (int i = 1; i < (int)s.body.size(); ++i)
    {
        s.body[i] = trailPointAt(s.trail, i * s.spacing);
    }
}

void NetBattle3DScene::trimTrail(Snake3D& s)
{
    double md = s.body.size() * s.spacing + s.spacing * 12;
    double w2 = 0;
    size_t kt = s.trail.size();
    for (size_t i = 0; i + 1 < s.trail.size(); ++i)
    {
        if (!s.trail[i].jump)
        {
            w2 += (s.trail[i + 1].pos - s.trail[i].pos).length();
        }
        if (w2 > md)
        {
            kt = i + 2;
            break;
        }
    }
    while (s.trail.size() > kt && s.trail.size() > 60)
    {
        s.trail.pop_back();
    }
}

void NetBattle3DScene::clampToBox(Snake3D& s)
{
    Vec3& h = s.body[0];
    double m = s.radius + 2;
    if (h.x < -boxX_ + m)
    {
        h.x = -boxX_ + m;
        if (s.dir.x < 0)
        {
            s.dir.x *= -0.3;
        }
    }
    if (h.x > boxX_ - m)
    {
        h.x = boxX_ - m;
        if (s.dir.x > 0)
        {
            s.dir.x *= -0.3;
        }
    }
    if (h.y < -boxY_ + m)
    {
        h.y = -boxY_ + m;
        if (s.dir.y < 0)
        {
            s.dir.y *= -0.3;
        }
    }
    if (h.y > boxY_ - m)
    {
        h.y = boxY_ - m;
        if (s.dir.y > 0)
        {
            s.dir.y *= -0.3;
        }
    }
    if (h.z < -boxZ_ + m)
    {
        h.z = -boxZ_ + m;
        if (s.dir.z < 0)
        {
            s.dir.z *= -0.3;
        }
    }
    if (h.z > boxZ_ - m)
    {
        h.z = boxZ_ - m;
        if (s.dir.z > 0)
        {
            s.dir.z *= -0.3;
        }
    }
    s.dir = s.dir.normalized();
}

void NetBattle3DScene::moveSnake(Snake3D& s, double dt)
{
    if (s.boosting)
    {
        addScore(s, -4.5 * dt);
        if (s.score <= 0)
        {
            s.score = 0;
            s.boosting = false;
        }
    }
    if (s.ringBoostTimer > 0)
    {
        s.ringBoostTimer -= dt;
    }
    if (s.portalCooldown > 0)
    {
        s.portalCooldown -= dt;
    }
    syncShape(s);
    double spd = s.boosting ? BOOST_SPEED : NORMAL_SPEED;
    if (s.player)
    {
        spd *= 1.35;
    }
    if (s.ringBoostTimer > 0)
    {
        spd *= RING_BOOST_MUL;
    }
    s.body[0] += s.dir * spd * dt;
    clampToBox(s);
    s.trail.push_front({ s.body[0], false });
    rebuildBodyFromTrail(s);
    trimTrail(s);
    syncShape(s);
}

void NetBattle3DScene::applyPortals()
{
    if (mode_ != Mode3D::Portal)
    {
        return;
    }
    for (auto& s : snakes_)
    {
        if (!s.alive || s.portalCooldown > 0)
        {
            continue;
        }
        for (const auto& pp : portals_)
        {
            double tr = s.radius + PORTAL_TRIG_R;
            Vec3 off;
            bool t = false;
            Vec3 en;
            if (DistSq(s.body[0], pp.a) <= tr * tr)
            {
                off = pp.b - pp.a;
                t = true;
                en = pp.bNorm;
            }
            else if (DistSq(s.body[0], pp.b) <= tr * tr)
            {
                off = pp.a - pp.b;
                t = true;
                en = pp.aNorm;
            }
            if (t)
            {
                for (auto& b : s.body)
                {
                    b += off;
                }
                for (auto& tp : s.trail)
                {
                    tp.pos += off;
                }
                s.body[0] += en * (tr + 40);
                s.body[0].x = clampv(s.body[0].x, -boxX_ + 20.0, boxX_ - 20.0);
                s.body[0].y = clampv(s.body[0].y, -boxY_ + 20.0, boxY_ - 20.0);
                s.body[0].z = clampv(s.body[0].z, -boxZ_ + 20.0, boxZ_ - 20.0);
                s.trail.push_front({ s.body[0], false });
                rebuildBodyFromTrail(s);
                s.portalCooldown = 1.5;
                break;
            }
        }
    }
}

void NetBattle3DScene::applyRings()
{
    for (size_t r = 0; r < rings_.size(); ++r)
    {
        rings_[r].y += std::sin(elapsed_ * 1.3 + (double)r) * 0.9;
        for (auto& s : snakes_)
        {
            if (!s.alive)
            {
                continue;
            }
            if (DistSq(s.body[0], rings_[r]) <= 72.0 * 72.0)
            {
                addScore(s, 6);
                s.ringBoostTimer = RING_BOOST_DUR;
                rings_[r] = randPos(220);
                break;
            }
        }
    }
}

void NetBattle3DScene::applyPortalFood(double dt)
{
    portalFoodTimer_ += dt;
    if (portalFoodTimer_ >= 4.5)
    {
        portalFoodTimer_ = 0;
        for (const auto& pp : portals_)
        {
            addBigFood(pp.a + Vec3(RandRange(-30, 30), RandRange(-30, 30), RandRange(-30, 30)));
            addBigFood(pp.b + Vec3(RandRange(-30, 30), RandRange(-30, 30), RandRange(-30, 30)));
        }
    }
}

void NetBattle3DScene::applyMode(double dt)
{
    (void)dt;
}

Vec3 NetBattle3DScene::boundaryF(const Vec3& h) const
{
    Vec3 o;
    auto p = [](double d)
        {
            double t = clampv((320 - d) / 320, 0.0, 1.0);
            return t * t * 4.2 + t;
        };
    if (h.x < -boxX_ + 320)
    {
        o.x += p(h.x + boxX_);
    }
    if (h.x > boxX_ - 320)
    {
        o.x -= p(boxX_ - h.x);
    }
    if (h.y < -boxY_ + 260)
    {
        o.y += p(h.y + boxY_);
    }
    if (h.y > boxY_ - 260)
    {
        o.y -= p(boxY_ - h.y);
    }
    if (h.z < -boxZ_ + 320)
    {
        o.z += p(h.z + boxZ_);
    }
    if (h.z > boxZ_ - 320)
    {
        o.z -= p(boxZ_ - h.z);
    }
    return o;
}

void NetBattle3DScene::updateAI(int idx, double dt)
{
    Snake3D& s = snakes_[idx];
    Vec3 head = s.body[0];
    Vec3 foodF;
    double bestF = -1;
    for (const auto& f : foods_)
    {
        Vec3 d = f.pos - head;
        double dist = std::sqrt(d.lengthSq() + 1);
        double des = (f.big ? 16 : 5) / dist;
        if (des > bestF)
        {
            bestF = des;
            foodF = d.normalized();
        }
    }
    Vec3 danger;
    for (int j = 0; j < isize(); ++j)
    {
        if (!snakes_[j].alive || j == idx)
        {
            continue;
        }
        for (size_t k = 0; k < snakes_[j].body.size(); k += 4)
        {
            Vec3 away = head - snakes_[j].body[k];
            double dist = std::sqrt(away.lengthSq() + 1e-6);
            if (dist < 200)
            {
                danger += away / dist * ((200 - dist) / 200) * 1.3;
            }
        }
    }
    Vec3 boundary = boundaryF(head);
    Vec3 desired = foodF * 2 + danger * 2 + boundary * 5;
    if (desired.lengthSq() < 1e-8)
    {
        desired = s.dir;
    }
    s.desiredDir = desired.normalized();
    s.dir = SteerToward(s.dir, s.desiredDir, 3.0 * dt);
    s.boosting = false;
}

void NetBattle3DScene::addSmallFood()
{
    Food3D f;
    f.big = false;
    f.radius = RandRange(3.5, 6);
    f.value = 1 + (f.radius - 3.5) / 2.5 * 2;
    f.pos = randPos(55);
    f.color = RGB(95, 220, 255);
    foods_.push_back(f);
}

void NetBattle3DScene::addSmallFoodAt(const Vec3& p)
{
    Food3D f;
    f.big = false;
    f.radius = RandRange(3.5, 6);
    f.value = 2;
    f.pos = p + Vec3(RandRange(-18, 18), RandRange(-18, 18), RandRange(-18, 18));
    f.color = RGB(95, 220, 255);
    foods_.push_back(f);
}

void NetBattle3DScene::addBigFood(const Vec3& p)
{
    Food3D f;
    f.big = true;
    f.radius = 10;
    f.value = 8;
    f.pos = p + Vec3(RandRange(-8, 8), RandRange(-8, 8), RandRange(-8, 8));
    f.color = RGB(255, 188, 60);
    foods_.push_back(f);
}

void NetBattle3DScene::maintainFoods()
{
    int sm = 0;
    for (const auto& f : foods_)
    {
        if (!f.big)
        {
            ++sm;
        }
    }
    while (sm < 160)
    {
        addSmallFood();
        ++sm;
    }
}

void NetBattle3DScene::consumeFoods()
{
    for (int i = (int)foods_.size() - 1; i >= 0; --i)
    {
        bool e = false;
        for (auto& s : snakes_)
        {
            if (!s.alive)
            {
                continue;
            }
            double rr = s.radius + foods_[i].radius + 8;
            if (DistSq(s.body[0], foods_[i].pos) <= rr * rr)
            {
                addScore(s, foods_[i].value);
                e = true;
                break;
            }
        }
        if (e)
        {
            foods_.erase(foods_.begin() + i);
        }
    }
}

void NetBattle3DScene::killSnake(int idx, int killer)
{
    if (idx < 0 || idx >= isize())
    {
        return;
    }
    Snake3D& s = snakes_[idx];
    if (!s.alive)
    {
        return;
    }
    s.alive = false;
    if (killer >= 0 && killer < isize() && killer != idx)
    {
        snakes_[killer].kills++;
        addScore(snakes_[killer], 6);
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

void NetBattle3DScene::handleCollisions()
{
    std::vector<int> db(snakes_.size(), -2);
    for (int i = 0; i < isize(); ++i)
    {
        if (!snakes_[i].alive)
        {
            continue;
        }
        bool hit = false;
        for (int j = 0; j < isize(); ++j)
        {
            if (!snakes_[j].alive || j == i)
            {
                continue;
            }
            for (size_t k = 0; k < snakes_[j].body.size(); k += 2)
            {
                double rr = snakes_[i].radius * 0.88 + snakes_[j].radius * 0.72;
                if (DistSq(snakes_[i].body[0], snakes_[j].body[k]) <= rr * rr)
                {
                    db[i] = j;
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
        if (db[i] != -2)
        {
            killSnake(i, db[i]);
        }
    }
}

void NetBattle3DScene::generatePortals()
{
    portals_.clear();
    int c = RandInt(2, 4);
    for (int i = 0; i < c; ++i)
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
            for (const auto& pp : portals_)
            {
                if (std::sqrt(DistSq(a, pp.a)) < 350 || std::sqrt(DistSq(b, pp.b)) < 350)
                {
                    ok = false;
                    break;
                }
            }
            if (ok)
            {
                portals_.push_back({ a, b, (b - a).normalized(), (a - b).normalized(), i });
                break;
            }
        }
    }
}

std::vector<BotSpec3D> NetBattle3DScene::botPool() const
{
    return {
        {L"游荡",Mind3D::Timid,RGB(80,170,255),0.72,1.80,1.00,0.58},
        {L"猛攻",Mind3D::Berserker,RGB(255,110,88),2.00,0.78,0.42,0.68},
        {L"拦截",Mind3D::Cutoff,RGB(255,155,68),1.58,0.95,0.58,0.88},
        {L"拾荒",Mind3D::Scavenger,RGB(178,118,255),0.82,1.08,1.98,0.58},
        {L"守区",Mind3D::Territorial,RGB(118,208,228),1.12,1.22,0.78,1.92}
    };
}

Snake3D NetBattle3DScene::makeSnake(const std::wstring& name, bool player, Mind3D mind, COLORREF bc, double a, double c, double g, double o)
{
    Snake3D s;
    s.name = name;
    s.player = player;
    s.mind = mind;
    s.aggression = a;
    s.caution = c;
    s.greed = g;
    s.objBias = o;
    s.score = 20;
    s.brainLevel = player ? 3 : RandInt(0, 2);
    if (player)
    {
        s.skin = { bc, BlendColor(bc, RGB(0, 0, 0), 0.4), SkinPattern::Solid };
    }
    else
    {
        s.skin = RandomSkin();
    }
    syncShape(s);
    Vec3 pos = randPos(300);
    Vec3 dir = Vec3(RandRange(-1, 1), RandRange(-0.3, 0.3), RandRange(-1, 1)).normalized();
    s.dir = dir;
    s.desiredDir = dir;
    int cnt = wantSegs(s);
    s.body.resize(cnt);
    for (int i = 0; i < cnt; ++i)
    {
        s.body[i] = pos - dir * (i * s.spacing);
    }
    s.trail.clear();
    for (int i = 0; i < cnt; ++i)
    {
        s.trail.push_back({ s.body[i], false });
    }
    return s;
}

void NetBattle3DScene::hostInit()
{
    snakes_.clear();
    foods_.clear();
    rings_.clear();
    portals_.clear();
    nameToIdx_.clear();
    snakeNetNames_.clear();
    elapsed_ = 0;
    done_ = false;
    won_ = false;
    committed_ = false;
    broadcastTimer_ = 0;
    portalFoodTimer_ = 0;
    spectating_ = false;
    firstPerson_ = false;
    resultInited_ = false;
    mouseReleased_ = false;
    clientSendTimer_ = 0;
    skinSent_ = true;
    const auto& names = NetClient::Get().playerList();
    numHumans_ = std::max(1, std::min((int)names.size(), 6));
    COLORREF pCols[] = { RGB(70,230,120), RGB(100,165,255), RGB(255,170,80), RGB(220,100,220), RGB(255,255,100), RGB(120,255,255) };
    for (int i = 0; i < numHumans_; ++i)
    {
        std::wstring wn(names[i].begin(), names[i].end());
        snakes_.push_back(makeSnake(wn, true, Mind3D::Player, pCols[i % 6], 1, 1, 1, 1));
        nameToIdx_[names[i]] = i;
        snakeNetNames_.push_back(names[i]);
    }
    localIdx_ = 0;
    {
        std::string myName = NetClient::Get().myName();
        for (int i = 0; i < numHumans_; ++i)
        {
            if (snakeNetNames_[i] == myName)
            {
                localIdx_ = i;
                break;
            }
        }
    }
    myDeathTime_ = -1;
    spectating_ = false;
    playerDied_.resize(numHumans_, false);
    auto pool = botPool();
    std::shuffle(pool.begin(), pool.end(), GlobalRng());
    int total = (int)(RandInt(7, 10) * 0.75);
    int bn = std::min((int)pool.size(), total);
    auto snkNames = SnakeNames::GenerateUnique(bn + 2);
    int ni = 0;
    for (int i = 0; i < bn; ++i)
    {
        const auto& sp = pool[i % pool.size()];
        std::wstring bname = (ni < (int)snkNames.size()) ? snkNames[ni++] : SnakeNames::Generate();
        COLORREF col = sp.baseCol;
        double ag = sp.aggr;
        double ca = sp.caut;
        double gr = sp.greed;
        double ob = sp.objBias;
        int br = -1;
        if (SnakeNames::IsSpecial(bname))
        {
            col = RGB(255, 215, 60);
            ag = 2;
            ca = 2;
            gr = 2;
            ob = 1.5;
            br = 4;
        }
        Snake3D s = makeSnake(bname, false, sp.mind, col, ag, ca, gr, ob);
        if (br >= 0)
        {
            s.brainLevel = br;
        }
        if (SnakeNames::IsSpecial(bname))
        {
            s.skin = { RGB(255,215,60),RGB(200,160,30),SkinPattern::Gradient };
        }
        snakes_.push_back(s);
        snakeNetNames_.push_back("");
    }
    for (int i = 0; i < 200; ++i)
    {
        addSmallFood();
    }
    Snake3D* p = mySnake();
    if (p)
    {
        camYaw_ = std::atan2(p->dir.z, p->dir.x);
        camPitch_ = std::asin(clampv(p->dir.y, -1.0, 1.0));
        rebuildCamBasis();
        camFocus_ = p->body[0] + Vec3(0, p->radius * 0.35, 0);
        camPos_ = camFocus_ - camFwd_ * 300;
    }
}

void NetBattle3DScene::hostUpdate(App& app, double dt)
{
    if (done_)
    {
        broadcastTimer_ += dt;
        if (broadcastTimer_ >= BROADCAST_INTERVAL)
        {
            broadcastTimer_ = 0;
            hostBroadcastState();
        }
        drainMessages();
        return;
    }
    elapsed_ += dt;
    maintainFoods();
    std::string sender;
    std::vector<char> data;
    uint32_t len;
    while (NetClient::Get().popMessage(sender, data, len))
    {
        if (len >= 1 && (uint8_t)data[0] == NET_INPUT)
        {
            hostProcessRemoteInput(data.data(), len, sender);
        }
    }
    {
        Snake3D& p = snakes_[localIdx_];
        if (p.alive)
        {
            Vec3 wish;
            if (app.input().down('W'))
            {
                wish += camFwd_;
            }
            if (app.input().down('S'))
            {
                wish -= camFwd_;
            }
            if (app.input().down('D'))
            {
                wish += camRight_;
            }
            if (app.input().down('A'))
            {
                wish -= camRight_;
            }
            if (wish.lengthSq() > 1e-6)
            {
                p.desiredDir = wish.normalized();
            }
            p.dir = SteerToward(p.dir, p.desiredDir, 2.95 * dt);
            p.boosting = (app.input().leftDown() || app.input().down(VK_SHIFT)) && p.score > 0.1;
        }
    }
    for (int i = numHumans_; i < isize(); ++i)
    {
        if (snakes_[i].alive)
        {
            updateAI(i, dt);
        }
    }
    for (auto& s : snakes_)
    {
        if (s.alive)
        {
            moveSnake(s, dt);
        }
    }
    applyMode(dt);
    consumeFoods();
    handleCollisions();
    const Snake3D* target = nullptr;
    if (snakes_[localIdx_].alive)
    {
        target = &snakes_[localIdx_];
    }
    else
    {
        spectating_ = true;
        for (int i = 0; i < numHumans_; ++i)
        {
            if (i < isize() && snakes_[i].alive)
            {
                target = &snakes_[i];
                break;
            }
        }
        if (!target)
        {
            for (int i = 0; i < isize(); ++i)
            {
                if (snakes_[i].alive)
                {
                    target = &snakes_[i];
                    break;
                }
            }
        }
    }
    if (target)
    {
        updateCamPlace(*target, dt);
    }
    if (localIdx_ >= 0 && localIdx_ < isize() && !snakes_[localIdx_].alive && myDeathTime_ < 0)
    {
        myDeathTime_ = elapsed_;
    }
    int humanAlive = 0;
    for (int i = 0; i < numHumans_; ++i)
    {
        if (i < isize() && snakes_[i].alive)
        {
            ++humanAlive;
        }
    }
    if (humanAlive == 0 && !done_)
    {
        done_ = true;
        if (myDeathTime_ < 0)
        {
            myDeathTime_ = elapsed_;
        }
        won_ = false;
        msg_ = L"全员阵亡";
    }
    if (!done_ && aliveCount() <= 1)
    {
        done_ = true;
        if (myDeathTime_ < 0)
        {
            myDeathTime_ = elapsed_;
        }
        if (snakes_[localIdx_].alive)
        {
            won_ = true;
            msg_ = L"你是最后的幸存者";
        }
        else
        {
            won_ = false;
            msg_ = L"游戏结束";
        }
    }
    broadcastTimer_ += dt;
    if (broadcastTimer_ >= BROADCAST_INTERVAL)
    {
        broadcastTimer_ = 0;
        hostBroadcastState();
    }
    if (done_)
    {
        hostBroadcastState();
    }
}

void NetBattle3DScene::hostProcessRemoteInput(const char* data, uint32_t len, const std::string& sender)
{
    if (len < sizeof(NetInput3D))
    {
        return;
    }
    NetInput3D inp;
    memcpy(&inp, data, sizeof(inp));
    auto it = nameToIdx_.find(sender);
    if (it == nameToIdx_.end())
    {
        return;
    }
    int idx = it->second;
    if (idx < 0 || idx >= isize() || !snakes_[idx].alive)
    {
        return;
    }
    Snake3D& s = snakes_[idx];
    Vec3 d(inp.wishX, inp.wishY, inp.wishZ);
    if (d.lengthSq() > 0.01)
    {
        s.desiredDir = d.normalized();
        s.dir = SteerToward(s.dir, s.desiredDir, 2.95 * 0.016);
    }
    s.boosting = inp.boosting != 0 && s.score > 0.1;
}

void NetBattle3DScene::hostBroadcastState()
{
    BinWriter w;
    w.putU8(NET_STATE);
    serializeState(w);
    NetClient::Get().sendBinary(w);
}

void NetBattle3DScene::clientUpdate(App& app, double dt)
{
    if (app.input().pressed(VK_ESCAPE))
    {
        app.input().setRelativeMode(false);
        NetClient::Get().leaveRoom();
        app.openLobby();
        return;
    }
    clientSendTimer_ += dt;
    if (clientSendTimer_ >= 0.05)
    {
        clientSendTimer_ = 0;
        NetInput3D inp;
        inp.type = NET_INPUT;
        Vec3 wish;
        if (app.input().down('W'))
        {
            wish += camFwd_;
        }
        if (app.input().down('S'))
        {
            wish -= camFwd_;
        }
        if (app.input().down('D'))
        {
            wish += camRight_;
        }
        if (app.input().down('A'))
        {
            wish -= camRight_;
        }
        if (wish.lengthSq() > 1e-6)
        {
            wish = wish.normalized();
        }
        else
        {
            wish = camFwd_;
        }
        inp.wishX = (float)wish.x;
        inp.wishY = (float)wish.y;
        inp.wishZ = (float)wish.z;
        inp.boosting = (app.input().leftDown() || app.input().down(VK_SHIFT)) ? 1 : 0;
        NetClient::Get().sendBinary((const char*)&inp, sizeof(inp));
    }
    std::string sender;
    std::vector<char> data;
    uint32_t len;
    while (NetClient::Get().popMessage(sender, data, len))
    {
        if (len >= 2 && (uint8_t)data[0] == NET_STATE)
        {
            clientApplyState(data.data() + 1, len - 1);
            std::string myName = NetClient::Get().myName();
            for (int i = 0; i < (int)snakeNetNames_.size(); ++i)
            {
                if (snakeNetNames_[i] == myName)
                {
                    localIdx_ = i;
                    break;
                }
            }
            if (!skinSent_ && localIdx_ >= 0 && localIdx_ < isize())
            {
                snakes_[localIdx_].skin = cachedSkin_;
                skinSent_ = true;
            }
        }
    }
    const Snake3D* target = nullptr;
    if (localIdx_ >= 0 && localIdx_ < isize())
    {
        if (snakes_[localIdx_].alive)
        {
            spectating_ = false;
            target = &snakes_[localIdx_];
        }
        else
        {
            spectating_ = true;
            if (myDeathTime_ < 0)
            {
                myDeathTime_ = elapsed_;
            }
            for (int i = 0; i < isize(); ++i)
            {
                if (snakes_[i].alive && snakes_[i].player)
                {
                    target = &snakes_[i];
                    break;
                }
            }
            if (!target)
            {
                for (int i = 0; i < isize(); ++i)
                {
                    if (snakes_[i].alive)
                    {
                        target = &snakes_[i];
                        break;
                    }
                }
            }
        }
    }
    if (target)
    {
        updateCamPlace(*target, dt);
    }
    if (done_ && !committed_)
    {
        won_ = (mySnake() && mySnake()->alive);
        if (myDeathTime_ < 0)
        {
            myDeathTime_ = elapsed_;
        }
        committed_ = true;
    }
}

void NetBattle3DScene::clientApplyState(const char* d, uint32_t l)
{
    BinReader r(d, l);
    deserializeState(r);
}

void NetBattle3DScene::serializeState(BinWriter& w) const
{
    w.putF((float)elapsed_);
    w.putU8(done_ ? 1 : 0);
    w.putU8(won_ ? 1 : 0);
    w.putU16((uint16_t)snakes_.size());
    for (int si = 0; si < (int)snakes_.size(); ++si)
    {
        const auto& s = snakes_[si];
        w.putU8(s.alive ? 1 : 0);
        w.putU8(s.boosting ? 1 : 0);
        w.putF((float)s.body[0].x);
        w.putF((float)s.body[0].y);
        w.putF((float)s.body[0].z);
        w.putF((float)s.dir.x);
        w.putF((float)s.dir.y);
        w.putF((float)s.dir.z);
        w.putF((float)s.score);
        w.putU16((uint16_t)s.kills);
        int cnt = (int)s.body.size();
        w.putU16((uint16_t)cnt);
        for (int i = 0; i < cnt; ++i)
        {
            w.putF((float)s.body[i].x);
            w.putF((float)s.body[i].y);
            w.putF((float)s.body[i].z);
        }
        w.putU8(GetRValue(s.skin.primary));
        w.putU8(GetGValue(s.skin.primary));
        w.putU8(GetBValue(s.skin.primary));
        w.putU8(GetRValue(s.skin.secondary));
        w.putU8(GetGValue(s.skin.secondary));
        w.putU8(GetBValue(s.skin.secondary));
        w.putU8((uint8_t)s.skin.pattern);
        w.putF((float)s.radius);
        w.putF((float)s.ringBoostTimer);
        w.putU8(s.player ? 1 : 0);
        static const std::string emptyStr;
        const std::string& nn = (si < (int)snakeNetNames_.size()) ? snakeNetNames_[si] : emptyStr;
        w.putU8((uint8_t)std::min((int)nn.size(), 39));
        w.write(nn.c_str(), std::min((int)nn.size(), 39));
        uint8_t dnWLen = (uint8_t)std::min((size_t)19, s.name.size());
        w.putU8(dnWLen);
        for (uint8_t k = 0; k < dnWLen; ++k)
        {
            w.putU16((uint16_t)s.name[k]);
        }
    }
    w.putU16((uint16_t)foods_.size());
    for (const auto& f : foods_)
    {
        w.putF((float)f.pos.x);
        w.putF((float)f.pos.y);
        w.putF((float)f.pos.z);
        w.putF((float)f.radius);
        w.putU8(f.big ? 1 : 0);
        w.putU8(GetRValue(f.color));
        w.putU8(GetGValue(f.color));
        w.putU8(GetBValue(f.color));
    }
}

void NetBattle3DScene::deserializeState(BinReader& r)
{
    elapsed_ = r.getF();
    done_ = r.getU8() != 0;
    r.getU8();
    uint16_t sc = r.getU16();
    snakes_.resize(sc);
    snakeNetNames_.resize(sc);
    for (uint16_t i = 0; i < sc; ++i)
    {
        Snake3D& s = snakes_[i];
        s.alive = r.getU8() != 0;
        s.boosting = r.getU8() != 0;
        float hx = r.getF();
        float hy = r.getF();
        float hz = r.getF();
        s.dir.x = r.getF();
        s.dir.y = r.getF();
        s.dir.z = r.getF();
        s.score = r.getF();
        s.kills = r.getU16();
        uint16_t bc = r.getU16();
        s.body.resize(bc);
        for (uint16_t j = 0; j < bc; ++j)
        {
            s.body[j].x = r.getF();
            s.body[j].y = r.getF();
            s.body[j].z = r.getF();
        }
        if (!s.body.empty())
        {
            s.body[0].x = hx;
            s.body[0].y = hy;
            s.body[0].z = hz;
        }
        uint8_t pr = r.getU8();
        uint8_t pg = r.getU8();
        uint8_t pb = r.getU8();
        uint8_t sr2 = r.getU8();
        uint8_t sg = r.getU8();
        uint8_t sb = r.getU8();
        s.skin.primary = RGB(pr, pg, pb);
        s.skin.secondary = RGB(sr2, sg, sb);
        s.skin.pattern = (SkinPattern)r.getU8();
        s.radius = r.getF();
        s.spacing = s.radius * 0.95;
        s.ringBoostTimer = r.getF();
        s.player = r.getU8() != 0;
        uint8_t nl = r.getU8();
        char nm[40] = {};
        r.read(nm, nl);
        nm[nl] = 0;
        snakeNetNames_[i] = std::string(nm);
        if (!r.eof())
        {
            uint8_t dnWLen = r.getU8();
            std::wstring dispName(dnWLen, L'\0');
            for (uint8_t k = 0; k < dnWLen; ++k)
            {
                dispName[k] = (wchar_t)r.getU16();
            }
            if (!dispName.empty())
            {
                s.name = dispName;
            }
            else if (!snakeNetNames_[i].empty())
            {
                s.name = std::wstring(snakeNetNames_[i].begin(), snakeNetNames_[i].end());
            }
        }
        else
        {
            std::wstring wn(snakeNetNames_[i].begin(), snakeNetNames_[i].end());
            if (!wn.empty())
            {
                s.name = wn;
            }
        }
    }
    foods_.clear();
    uint16_t fcc = r.getU16();
    for (uint16_t i = 0; i < fcc; ++i)
    {
        Food3D f;
        f.pos.x = r.getF();
        f.pos.y = r.getF();
        f.pos.z = r.getF();
        f.radius = r.getF();
        f.big = r.getU8() != 0;
        uint8_t cr = r.getU8();
        uint8_t cg = r.getU8();
        uint8_t cb = r.getU8();
        f.color = RGB(cr, cg, cb);
        foods_.push_back(f);
    }
}

void NetBattle3DScene::rebuildCamBasis()
{
    camFwd_ = FromYawPitch(camYaw_, camPitch_).normalized();
    Vec3 right = Cross(camFwd_, wUp());
    if (right.lengthSq() < 1e-8)
    {
        right = Vec3(0, 0, 1);
    }
    camRight_ = right.normalized();
    camUp_ = Cross(camRight_, camFwd_).normalized();
}

void NetBattle3DScene::updateCamLook(App& app)
{
    Vec2 md = app.input().mouseDelta();
    camYaw_ += md.x * 0.0035;
    camPitch_ -= md.y * 0.0026;
    camPitch_ = clampv(camPitch_, -1.18, 1.18);
    rebuildCamBasis();
}

void NetBattle3DScene::updateCamPlace(const Snake3D& p, double dt)
{
    Vec3 ft = p.body[0] + Vec3(0, p.radius * 0.35, 0);
    camFocus_ = Lerp(camFocus_, ft, ApproachFactor(firstPerson_ ? 16.0 : 10.0, dt));
    if (firstPerson_)
    {
        camPos_ = camFocus_;
    }
    else
    {
        Vec3 des = camFocus_ - camFwd_ * 300;
        des.x = clampv(des.x, -boxX_ + 10.0, boxX_ - 10.0);
        des.y = clampv(des.y, -boxY_ + 10.0, boxY_ - 10.0);
        des.z = clampv(des.z, -boxZ_ + 10.0, boxZ_ - 10.0);
        camPos_ = Lerp(camPos_, des, ApproachFactor(9.0, dt));
    }
}

NetBattle3DScene::Proj NetBattle3DScene::project(const Vec3& p) const
{
    Vec3 rel = p - camPos_;
    double cx = Dot(rel, camRight_);
    double cy = Dot(rel, camUp_);
    double cz = Dot(rel, camFwd_);
    if (cz <= 8)
    {
        return {};
    }
    double focal = 760;
    return { true, VIEW_W * 0.5 + cx * focal / cz, WINDOW_H * 0.5 - cy * focal / cz, focal / cz, cz };
}

void NetBattle3DScene::drawWorld() const
{
    setfillcolor(RGB(8, 12, 22));
    solidrectangle(0, 0, VIEW_W, WINDOW_H);
    std::array<Vec3, 8> co = {
        Vec3(-boxX_,-boxY_,-boxZ_), Vec3(boxX_,-boxY_,-boxZ_),
        Vec3(boxX_,boxY_,-boxZ_),   Vec3(-boxX_,boxY_,-boxZ_),
        Vec3(-boxX_,-boxY_,boxZ_),  Vec3(boxX_,-boxY_,boxZ_),
        Vec3(boxX_,boxY_,boxZ_),    Vec3(-boxX_,boxY_,boxZ_)
    };
    int edges[12][2] = { {0,1},{1,2},{2,3},{3,0},{4,5},{5,6},{6,7},{7,4},{0,4},{1,5},{2,6},{3,7} };
    setlinecolor(RGB(42, 68, 112));
    for (int i = 0; i < 12; ++i)
    {
        Proj a = project(co[edges[i][0]]);
        Proj b = project(co[edges[i][1]]);
        if (a.ok && b.ok)
        {
            line(iround(a.x), iround(a.y), iround(b.x), iround(b.y));
        }
    }
    struct Blob
    {
        double depth;
        int x;
        int y;
        int r;
        COLORREF color;
        bool head;
        bool ringB;
    };
    std::vector<Blob> blobs;
    for (const auto& f : foods_)
    {
        Proj p = project(f.pos);
        if (!p.ok)
        {
            continue;
        }
        if (p.x < -40 || p.x > VIEW_W + 40 || p.y < -40 || p.y > WINDOW_H + 40)
        {
            continue;
        }
        blobs.push_back({ p.depth, iround(p.x), iround(p.y), std::max(2, iround(f.radius * p.scale)), f.color, false, false });
    }
    for (int si = 0; si < (int)snakes_.size(); ++si)
    {
        const auto& s = snakes_[si];
        if (!s.alive)
        {
            continue;
        }
        int total = (int)s.body.size();
        bool isMe = (si == localIdx_);
        size_t startSeg = (firstPerson_ && isMe) ? std::min((size_t)6, s.body.size()) : 0;
        for (size_t i = startSeg; i < s.body.size(); ++i)
        {
            Proj p = project(s.body[i]);
            if (!p.ok)
            {
                continue;
            }
            if (p.x < -50 || p.x > VIEW_W + 50 || p.y < -50 || p.y > WINDOW_H + 50)
            {
                continue;
            }
            double t = total <= 1 ? 0 : (double)i / (total - 1);
            COLORREF col = SkinColor(s.skin, (int)i, total);
            col = BlendColor(col, RGB(18, 22, 32), t * 0.48);
            blobs.push_back({ p.depth, iround(p.x), iround(p.y), std::max(2, iround(s.radius * (1 - t * 0.18) * p.scale)), col, i == 0, s.ringBoostTimer > 0 && i == 0 });
        }
    }
    std::sort(blobs.begin(), blobs.end(), [](const Blob& a, const Blob& b)
              {
                  return a.depth > b.depth;
              });
    for (const auto& b : blobs)
    {
        double fog = clampv((b.depth - 160) / 1800.0, 0.0, 0.78);
        setfillcolor(BlendColor(b.color, RGB(10, 14, 24), fog));
        solidcircle(b.x, b.y, b.r);
        if (b.head)
        {
            setlinecolor(BlendColor(RGB(242, 242, 248), RGB(10, 14, 24), fog * 0.6));
            circle(b.x, b.y, b.r + 2);
            if (b.ringB)
            {
                setlinecolor(BlendColor(RGB(120, 240, 180), RGB(10, 14, 24), fog * 0.4));
                circle(b.x, b.y, b.r + 5);
                circle(b.x, b.y, b.r + 8);
            }
        }
    }
    setlinecolor(RGB(175, 190, 210));
    int cx2 = VIEW_W / 2;
    int cy2 = WINDOW_H / 2;
    line(cx2 - 10, cy2, cx2 - 4, cy2);
    line(cx2 + 4, cy2, cx2 + 10, cy2);
    line(cx2, cy2 - 10, cx2, cy2 - 4);
    line(cx2, cy2 + 4, cx2, cy2 + 10);
}

void NetBattle3DScene::drawMiniMap() const
{
    int mw = 200;
    int mh = 160;
    int mx = VIEW_W - mw - 14;
    int my = WINDOW_H - mh - 14;
    HUD_Box(mx, my, mw, mh, RGB(8, 12, 18), 0.55);
    setlinecolor(RGB(42, 65, 105));
    rectangle(mx, my, mx + mw, my + mh);
    HUD_Text(mx + 6, my + 4, 15, RGB(160, 180, 210), L"联机");
    RECT map = MakeRect(mx + 6, my + 24, mw - 12, mh - 30);
    setfillcolor(RGB(12, 18, 26));
    solidrectangle(map.left, map.top, map.right, map.bottom);
    setlinecolor(RGB(50, 78, 118));
    rectangle(map.left, map.top, map.right, map.bottom);
    auto mini = [&](const Vec3& p) -> Vec2
        {
            return Vec2(map.left + (p.x + boxX_) / (boxX_ * 2) * (map.right - map.left), map.top + (p.z + boxZ_) / (boxZ_ * 2) * (map.bottom - map.top));
        };
    for (const auto& s : snakes_)
    {
        if (!s.alive)
        {
            continue;
        }
        Vec2 m = mini(s.body[0]);
        setfillcolor(s.skin.primary);
        solidcircle(iround(m.x), iround(m.y), s.player ? 4 : 2);
        if (s.player)
        {
            setlinecolor(RGB(255, 255, 255));
            circle(iround(m.x), iround(m.y), 5);
        }
    }
    const Snake3D* pl = mySnake();
    if (pl && pl->alive)
    {
        Vec2 m = mini(pl->body[0]);
        Vec2 d = Vec2(pl->dir.x, pl->dir.z).normalized() * 12;
        setlinecolor(RGB(255, 255, 255));
        line(iround(m.x), iround(m.y), iround(m.x + d.x), iround(m.y + d.y));
    }
}

void NetBattle3DScene::drawHUD() const
{
    const Snake3D* me = mySnake();
    if (!me)
    {
        return;
    }
    int y = 10;
    HUD_Text(16, y, 22, RGB(235, 242, 255), L"存活 " + std::to_wstring(aliveCount()) + L"    排名 " + std::to_wstring(myRank()) + L"    击杀 " + std::to_wstring(me->kills));
    y += 28;
    if (me->boosting)
    {
        HUD_Text(16, y, 19, RGB(255, 185, 82), L"▶ 冲刺中");
    }
    else if (me->ringBoostTimer > 0)
    {
        HUD_Text(16, y, 19, RGB(120, 240, 180), L"▶ 环门加速");
    }
    y += 24;
    HUD_Text(16, y, 17, RGB(110, 130, 168), isHost_ ? L"[主机]" : L"[客户端]");
    y += 22;
    HUD_Text(16, y, 17, RGB(110, 130, 168), firstPerson_ ? L"第一人称 [V切换]" : L"第三人称 [V切换]");
    std::vector<std::tuple<int, std::wstring, int, COLORREF>> entries;
    std::vector<int> order;
    for (int i = 0; i < isize(); ++i)
    {
        if (snakes_[i].alive)
        {
            order.push_back(i);
        }
    }
    std::sort(order.begin(), order.end(), [this](int a, int b)
              {
                  return snakes_[a].score > snakes_[b].score;
              });
    int shown = 0;
    for (int i = 0; i < (int)order.size() && shown < 10; ++i)
    {
        const Snake3D& s = snakes_[order[i]];
        std::wstring ln;
        if (s.player)
        {
            ln = L"▶ " + s.name;
        }
        else if (SnakeNames::IsSpecial(s.name))
        {
            ln = L"★ " + s.name;
        }
        else
        {
            ln = s.name;
        }
        COLORREF col = s.player ? RGB(115, 252, 168) : s.skin.primary;
        entries.push_back({ shown + 1, ln, (int)s.score, col });
        ++shown;
    }
    HUD_Leaderboard(VIEW_W - 16, 10, entries);
    HUD_TextCenter(VIEW_W / 2, WINDOW_H - 30, 17, RGB(90, 110, 145), L"联机 3D · WASD移动 · 鼠标视角 · 左键冲刺 · V切换视角 · ESC退出");
}

void NetBattle3DScene::drawResult() const
{
    const Snake3D* me = mySnake();
    std::vector<std::pair<std::wstring, std::wstring>> stats;
    stats.push_back({ L"模式", L"联机 3D · " + ModeName3D(mode_) });
    stats.push_back({ L"结果", won_ ? L"胜利" : L"阵亡" });
    if (me)
    {
        stats.push_back({ L"击杀数", std::to_wstring(me->kills) });
        stats.push_back({ L"最终得分", std::to_wstring((int)me->score) });
    }
    double survTime = (myDeathTime_ >= 0) ? myDeathTime_ : elapsed_;
    stats.push_back({ L"存活时间", ToWStr(survTime, 1) + L" 秒" });
    RECT box = DrawResultScreen(won_ ? L"胜利" : L"阵亡", won_ ? RGB(115, 252, 168) : RGB(252, 125, 125), stats, L"", true);
    const_cast<NetBattle3DScene*>(this)->resultBackRc_ = MakeRect((box.left + box.right) / 2 - 80, box.bottom - 58, 160, 44);
    const_cast<NetBattle3DScene*>(this)->resultInited_ = true;
}

std::unique_ptr<Scene> CreateNetBattle3DScene(Mode3D mode, bool h)
{
    return std::make_unique<NetBattle3DScene>(mode, h);
}