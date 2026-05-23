#include "NetBattle2D.h"
#include "App.h"
#include "HUD.h"
#include "Overlay.h"
#include "SnakeDraw.h"
#include "DrawCore.h"
#include "NetClient.h"
#include "SnakeNames.h"

NetBattle2DScene::NetBattle2DScene(Mode2D m, bool host) : mode_(m), isHost_(host)
{
    if (isHost_)
    {
        hostInit();
    }
}

void NetBattle2DScene::onEnter(App& app)
{
    app.input().setRelativeMode(false);
    cachedSkin_ = BuildSkin(app.save().skinPattern, app.save().skinPrimary, app.save().skinSecondary);
    if (isHost_ && localIdx_ >= 0 && localIdx_ < isize())
    {
        snakes_[localIdx_].skin = cachedSkin_;
    }
    skinSent_ = isHost_;
}

void NetBattle2DScene::onExit(App& app)
{
    app.input().setRelativeMode(false);
}

void NetBattle2DScene::update(App& app, double dt)
{
    NetClient::Get().pollMessages();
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
            NetClient::Get().leaveRoom();
            app.openLobby();
            return;
        }
        Vec2 mp = app.input().mousePos();
        if (app.input().leftPressed() && PtInRect2(resultBackRc_, mp))
        {
            NetClient::Get().leaveRoom();
            app.openLobby();
            return;
        }
        return;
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

void NetBattle2DScene::render(App& app)
{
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

void NetBattle2DScene::drainMessages()
{
    std::string s;
    std::vector<char> d;
    uint32_t l;
    while (NetClient::Get().popMessage(s, d, l))
    {
    }
}

Vec2 NetBattle2DScene::toScr(const Vec2& p) const
{
    return { p.x - camera_.x + VIEW_W * 0.5, p.y - camera_.y + WINDOW_H * 0.5 };
}

bool NetBattle2DScene::onScr(const Vec2& p, double m) const
{
    return p.x >= -m && p.x <= VIEW_W + m && p.y >= -m && p.y <= WINDOW_H + m;
}

Snake2D* NetBattle2DScene::mySnake()
{
    return (localIdx_ >= 0 && localIdx_ < isize()) ? &snakes_[localIdx_] : nullptr;
}

const Snake2D* NetBattle2DScene::mySnake() const
{
    return (localIdx_ >= 0 && localIdx_ < isize()) ? &snakes_[localIdx_] : nullptr;
}

int NetBattle2DScene::aliveCount() const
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

int NetBattle2DScene::myRank() const
{
    const Snake2D* me = mySnake();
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

Vec2 NetBattle2DScene::randPos(double m) const
{
    return { RandRange(m, worldW_ - m), RandRange(m, worldH_ - m) };
}

double NetBattle2DScene::radFromScore(const Snake2D& s) const
{
    return clampv(10.0 + std::sqrt(std::max(0.0, s.score)) * 0.65, 10.5, 18.0);
}

int NetBattle2DScene::wantSegs(const Snake2D& s) const
{
    return clampv((int)(10 + s.score * 0.65), 10, 260);
}

void NetBattle2DScene::syncShape(Snake2D& s)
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

void NetBattle2DScene::addScore(Snake2D& s, double d)
{
    s.score = std::max(0.0, s.score + d);
    syncShape(s);
}

Vec2 NetBattle2DScene::trailPointAt(const std::deque<TrailPt2D>& trail, double td) const
{
    if (trail.empty())
    {
        return {};
    }
    double walked = 0;
    for (size_t i = 0; i + 1 < trail.size(); ++i)
    {
        if (trail[i].jump)
        {
            continue;
        }
        double sl = (trail[i + 1].pos - trail[i].pos).length();
        if (walked + sl >= td)
        {
            double rm = td - walked;
            double t = sl > 1e-9 ? rm / sl : 0;
            return Lerp(trail[i].pos, trail[i + 1].pos, clampv(t, 0.0, 1.0));
        }
        walked += sl;
    }
    return trail.back().pos;
}

void NetBattle2DScene::rebuildBodyFromTrail(Snake2D& s)
{
    for (int i = 1; i < (int)s.body.size(); ++i)
    {
        s.body[i] = trailPointAt(s.trail, i * s.spacing);
    }
}

void NetBattle2DScene::trimTrail(Snake2D& s)
{
    double md = s.body.size() * s.spacing + s.spacing * 12;
    double walked = 0;
    size_t kt = s.trail.size();
    for (size_t i = 0; i + 1 < s.trail.size(); ++i)
    {
        if (!s.trail[i].jump)
        {
            walked += (s.trail[i + 1].pos - s.trail[i].pos).length();
        }
        if (walked > md)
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

void NetBattle2DScene::clampToWorld(Snake2D& s)
{
    Vec2& h = s.body[0];
    double margin = s.radius + 2;
    if (h.x < margin)
    {
        h.x = margin;
        if (s.dir.x < 0)
        {
            s.dir.x *= -0.3;
        }
    }
    if (h.x > worldW_ - margin)
    {
        h.x = worldW_ - margin;
        if (s.dir.x > 0)
        {
            s.dir.x *= -0.3;
        }
    }
    if (h.y < margin)
    {
        h.y = margin;
        if (s.dir.y < 0)
        {
            s.dir.y *= -0.3;
        }
    }
    if (h.y > worldH_ - margin)
    {
        h.y = worldH_ - margin;
        if (s.dir.y > 0)
        {
            s.dir.y *= -0.3;
        }
    }
    s.dir = s.dir.normalized();
}

void NetBattle2DScene::moveSnake(Snake2D& s, double dt)
{
    if (s.boosting)
    {
        addScore(s, -4.5 * dt);
        if (s.score <= 0)
        {
            s.boosting = false;
        }
    }
    syncShape(s);
    if (s.portalCooldown > 0)
    {
        s.portalCooldown -= dt;
    }
    double spd = s.boosting ? BOOST_SPEED : NORMAL_SPEED;
    s.body[0] += s.dir * spd * dt;
    clampToWorld(s);
    s.trail.push_front({ s.body[0], false });
    rebuildBodyFromTrail(s);
    trimTrail(s);
    syncShape(s);
}

void NetBattle2DScene::applyPortals()
{
    if (mode_ != Mode2D::Portal)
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
            double trigR = s.radius + 28;
            Vec2 off;
            bool t = false;
            if (DistSq(s.body[0], pp.a) <= trigR * trigR)
            {
                off = pp.b - pp.a;
                t = true;
            }
            else if (DistSq(s.body[0], pp.b) <= trigR * trigR)
            {
                off = pp.a - pp.b;
                t = true;
            }
            if (t)
            {
                s.body[0] += off;
                s.body[0] += s.dir * (trigR + 20);
                s.body[0].x = clampv(s.body[0].x, 20.0, worldW_ - 20.0);
                s.body[0].y = clampv(s.body[0].y, 20.0, worldH_ - 20.0);
                s.trail.push_front({ s.body[0] - s.dir * (s.spacing * 3), true });
                s.trail.push_front({ s.body[0] - s.dir * (s.spacing * 2), false });
                s.trail.push_front({ s.body[0] - s.dir * (s.spacing * 1), false });
                s.trail.push_front({ s.body[0], false });
                rebuildBodyFromTrail(s);
                s.portalCooldown = 1.0;
                break;
            }
        }
    }
}

Vec2 NetBattle2DScene::portalRoute(const Vec2& from, const Vec2& tgt) const
{
    if (mode_ != Mode2D::Portal || portals_.empty())
    {
        return {};
    }
    double direct = std::sqrt(DistSq(from, tgt));
    Vec2 best;
    double bd = direct;
    for (const auto& pp : portals_)
    {
        double ra = std::sqrt(DistSq(from, pp.a)) + 60 + std::sqrt(DistSq(pp.b, tgt));
        double rb = std::sqrt(DistSq(from, pp.b)) + 60 + std::sqrt(DistSq(pp.a, tgt));
        if (ra + 160 < bd)
        {
            bd = ra;
            best = (pp.a - from).normalized();
        }
        if (rb + 160 < bd)
        {
            bd = rb;
            best = (pp.b - from).normalized();
        }
    }
    return best;
}

void NetBattle2DScene::addSmallFood()
{
    Food2D f;
    f.big = false;
    f.radius = RandRange(2.5, 4.5);
    f.value = 1 + (f.radius - 2.5) / 2 * 2;
    f.pos = randPos(40);
    f.color = RGB(90, 215, 255);
    foods_.push_back(f);
}

void NetBattle2DScene::addSmallFoodAt(const Vec2& p)
{
    Food2D f;
    f.big = false;
    f.radius = RandRange(2.5, 4.5);
    f.value = 2;
    f.pos = p + Vec2(RandRange(-18, 18), RandRange(-18, 18));
    f.pos.x = clampv(f.pos.x, 30.0, worldW_ - 30.0);
    f.pos.y = clampv(f.pos.y, 30.0, worldH_ - 30.0);
    f.color = RGB(100, 210, 255);
    foods_.push_back(f);
}

void NetBattle2DScene::addBigFood(const Vec2& p)
{
    Food2D f;
    f.big = true;
    f.radius = 8.8;
    f.value = 8;
    f.pos = p + Vec2(RandRange(-8, 8), RandRange(-8, 8));
    f.pos.x = clampv(f.pos.x, 30.0, worldW_ - 30.0);
    f.pos.y = clampv(f.pos.y, 30.0, worldH_ - 30.0);
    f.color = RGB(255, 188, 60);
    foods_.push_back(f);
}

void NetBattle2DScene::maintainFoods()
{
    int sm = 0;
    for (const auto& f : foods_)
    {
        if (!f.big)
        {
            ++sm;
        }
    }
    int tgt = 200 + aliveCount() * 12;
    while (sm < tgt)
    {
        addSmallFood();
        ++sm;
    }
}

void NetBattle2DScene::consumeFoods()
{
    for (int i = (int)foods_.size() - 1; i >= 0; --i)
    {
        bool eaten = false;
        for (auto& s : snakes_)
        {
            if (!s.alive)
            {
                continue;
            }
            double rr = s.radius + foods_[i].radius + 2;
            if (DistSq(s.body[0], foods_[i].pos) <= rr * rr)
            {
                addScore(s, foods_[i].value);
                eaten = true;
                break;
            }
        }
        if (eaten)
        {
            foods_.erase(foods_.begin() + i);
        }
    }
}

void NetBattle2DScene::killSnake(int idx, int killer)
{
    if (idx < 0 || idx >= isize())
    {
        return;
    }
    Snake2D& s = snakes_[idx];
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

void NetBattle2DScene::handleCollisions()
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
                double rr = snakes_[i].radius * 0.92 + snakes_[j].radius * 0.78;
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

Vec2 NetBattle2DScene::boundaryForce(const Vec2& h) const
{
    Vec2 out;
    auto push = [](double d)
        {
            double t = clampv((420.0 - d) / 420.0, 0.0, 1.0);
            return t * t * 4 + t;
        };
    if (h.x < 420)
    {
        out.x += push(h.x);
    }
    if (h.x > worldW_ - 420)
    {
        out.x -= push(worldW_ - h.x);
    }
    if (h.y < 420)
    {
        out.y += push(h.y);
    }
    if (h.y > worldH_ - 420)
    {
        out.y -= push(worldH_ - h.y);
    }
    return out;
}

Vec2 NetBattle2DScene::modeObjective(int idx) const
{
    if (mode_ == Mode2D::Beacon && !beacons_.empty())
    {
        Vec2 head = snakes_[idx].body[0];
        double best = 1e18;
        Vec2 bp = beacons_[0];
        for (const auto& b : beacons_)
        {
            double d = DistSq(head, b);
            if (d < best)
            {
                best = d;
                bp = b;
            }
        }
        return bp;
    }
    return wCenter();
}

void NetBattle2DScene::updateAI(int index, double dt)
{
    Snake2D& s = snakes_[index];
    Vec2 head = s.body[0];
    bool isShenJian = (s.name == L"沈坚");
    double turnMul = isShenJian ? 14.0 : (2.5 + s.brainLevel * 2.8);
    double visionR = isShenJian ? 900.0 : (350 + s.brainLevel * 80);
    double boostThresh = isShenJian ? 4.0 : (8.0 + (3 - s.brainLevel) * 4.0);
    s.phaseTimer -= dt;
    if (s.phaseTimer <= 0)
    {
        s.phaseTimer = RandRange(0.6, 2.2);
        double myScore = s.score;
        int smallerCount = 0;
        int biggerCount = 0;
        int nearThreat = 0;
        for (int j = 0; j < isize(); ++j)
        {
            if (j == index || !snakes_[j].alive)
            {
                continue;
            }
            double dist = std::sqrt(DistSq(snakes_[j].body[0], head));
            if (snakes_[j].score < myScore * 0.8)
            {
                ++smallerCount;
            }
            if (snakes_[j].score > myScore * 1.3)
            {
                ++biggerCount;
            }
            if (dist < 300 && snakes_[j].score > myScore * 1.2)
            {
                ++nearThreat;
            }
        }
        if (nearThreat > 0 && !isShenJian && s.caution > 1.0)
        {
            s.aiPhase = 3;
        }
        else if (smallerCount > 0 && myScore > 25 && s.aggression > 1.0)
        {
            s.aiPhase = (RandRange(0, 1) < 0.4) ? 2 : 1;
        }
        else
        {
            s.aiPhase = 0;
        }
        if (isShenJian)
        {
            if (smallerCount > 0 && myScore > 15)
            {
                s.aiPhase = (RandRange(0, 1) < 0.6) ? 2 : 1;
            }
            else
            {
                s.aiPhase = 0;
            }
            if (nearThreat > 1)
            {
                s.aiPhase = 3;
            }
        }
    }
    s.mistakeCd -= dt;
    bool makingMistake = false;
    if (!isShenJian && s.mistakeCd <= 0)
    {
        double mistakeChance = 0.012 + (3 - s.brainLevel) * 0.008;
        if (RandRange(0, 1) < mistakeChance)
        {
            makingMistake = true;
            s.mistakeCd = RandRange(0.3, 1.2);
        }
    }
    Vec2 foodF;
    Vec2 bigFoodF;
    double bestF = -1;
    double bestBig = -1;
    for (const auto& f : foods_)
    {
        Vec2 delta = f.pos - head;
        double dist = std::sqrt(delta.lengthSq() + 1);
        if (dist > visionR)
        {
            continue;
        }
        double des = (f.big ? 22 : 7) / dist * (f.big ? s.greed * 1.5 : 1.0);
        if (isShenJian && f.big)
        {
            des *= 3.0;
        }
        if (des > bestF)
        {
            bestF = des;
            foodF = delta.normalized();
        }
        if (f.big && des > bestBig)
        {
            bestBig = des;
            bigFoodF = delta.normalized();
        }
    }
    Vec2 danger;
    Vec2 incomingBoostDodge;
    for (int j = 0; j < isize(); ++j)
    {
        if (!snakes_[j].alive || j == index)
        {
            continue;
        }
        if (snakes_[j].boosting)
        {
            Vec2 toMe = head - snakes_[j].body[0];
            double dist = toMe.length();
            if (dist < 400 && dist > 5)
            {
                double dot = Dot(snakes_[j].dir, toMe.normalized());
                if (dot > 0.6)
                {
                    Vec2 perp = toMe.perp().normalized();
                    incomingBoostDodge += perp * (3.0 / (dist * 0.01 + 0.1));
                }
            }
        }
        for (size_t k = 0; k < snakes_[j].body.size(); k += 2)
        {
            Vec2 away = head - snakes_[j].body[k];
            double dist = std::sqrt(away.lengthSq() + 1e-6);
            double react = 220 + s.radius * 5 + s.caution * 60;
            if (isShenJian)
            {
                react += 120;
            }
            if (dist < react)
            {
                danger += away / dist * ((react - dist) / react) * (1.5 + s.caution * 0.5);
            }
        }
    }
    Vec2 directAtk;
    int preyIdx = -1;
    double preyDist = 1e18;
    for (int j = 0; j < isize(); ++j)
    {
        if (j == index || !snakes_[j].alive)
        {
            continue;
        }
        double dist = std::sqrt(DistSq(snakes_[j].body[0], head));
        if (dist > visionR)
        {
            continue;
        }
        double scoreRatio = snakes_[j].score / std::max(1.0, s.score);
        double maxRatio = isShenJian ? 1.5 : (0.9 + s.aggression * 0.15);
        if (scoreRatio < maxRatio && dist < preyDist)
        {
            preyDist = dist;
            preyIdx = j;
        }
    }
    if (preyIdx >= 0)
    {
        directAtk = (snakes_[preyIdx].body[0] - head).normalized();
    }
    Vec2 encircleF;
    if (s.aiPhase == 2 && preyIdx >= 0)
    {
        s.encircleTarget = preyIdx;
        Vec2 toPrey = snakes_[preyIdx].body[0] - head;
        double dist = toPrey.length();
        if (dist > 5)
        {
            Vec2 tangent = toPrey.perp().normalized() * (double)s.orbitSign;
            double orbitR = 120 + s.radius * 2;
            if (dist > orbitR)
            {
                encircleF = toPrey.normalized() * 2.0 + tangent * 1.5;
            }
            else
            {
                encircleF = tangent * 2.5 + toPrey.normalized() * 0.3;
            }
        }
    }
    Vec2 boundary = boundaryForce(head);
    Vec2 wanderF;
    s.wanderTimer -= dt;
    if (s.wanderTimer <= 0)
    {
        s.wanderTimer = RandRange(0.6, 1.8);
        s.wanderTarget = randPos(320);
    }
    wanderF = (s.wanderTarget - head).normalized();
    Vec2 objF;
    double objW = 0.3;
    if (mode_ == Mode2D::Storm)
    {
        objF = (stormCenter_ - head).normalized();
        objW = 2.5;
    }
    else if (mode_ == Mode2D::Beacon && !beacons_.empty())
    {
        double best = 1e18;
        Vec2 bp;
        for (const auto& b : beacons_)
        {
            double d = DistSq(b, head);
            if (d < best)
            {
                best = d;
                bp = b;
            }
        }
        objF = (bp - head).normalized();
        objW = 1.8;
    }
    else if (mode_ == Mode2D::Fog)
    {
        objF = (fogStormCenter_ - head).normalized();
        objW = 1.5;
    }
    Vec2 portalF = portalRoute(head, (preyIdx >= 0) ? snakes_[preyIdx].body[0] : s.wanderTarget);
    double portalW = (portalF.lengthSq() > 0.1) ? 1.5 : 0;
    Vec2 desired;
    switch (s.aiPhase)
    {
    case 0:
        desired = foodF * (2.5 + s.greed) + bigFoodF * (2.0 + s.greed) + danger * (2.5 + s.caution) + boundary * 5 + wanderF * 0.4 + objF * objW + portalF * portalW + incomingBoostDodge * 4;
        s.boosting = false;
        break;
    case 1:
        desired = directAtk * (3.5 + s.aggression) + foodF * 0.8 + danger * (1.5 + s.caution * 0.5) + boundary * 5 + objF * objW * 0.5 + portalF * portalW + incomingBoostDodge * 3;
        s.boosting = preyIdx >= 0 && preyDist < (isShenJian ? 500 : 350) && s.score > boostThresh && Dot(s.dir, directAtk) > 0.7;
        break;
    case 2:
        desired = encircleF * 3.5 + danger * 1.5 + boundary * 5 + incomingBoostDodge * 3;
        s.boosting = preyIdx >= 0 && preyDist < 180 && s.score > boostThresh && Dot(s.dir, directAtk) > 0.6;
        break;
    case 3:
        desired = danger * 5 + boundary * 4 + foodF * 0.5 + objF * objW + incomingBoostDodge * 6;
        s.boosting = (danger.lengthSq() > 0.5) && s.score > boostThresh;
        break;
    default:
        desired = foodF * 2 + danger * 2 + boundary * 5 + wanderF * 0.5;
        break;
    }
    if (boundary.lengthSq() > 1.5)
    {
        desired += boundary * 4;
    }
    if (desired.lengthSq() < 1e-8)
    {
        desired = s.dir;
    }
    if (makingMistake)
    {
        double angle = RandRange(-1.2, 1.2);
        double cs = std::cos(angle);
        double sn2 = std::sin(angle);
        desired = Vec2(desired.x * cs - desired.y * sn2, desired.x * sn2 + desired.y * cs);
    }
    s.desiredDir = desired.normalized();
    s.dir = RotateToward(s.dir, s.desiredDir, turnMul * dt);
    if (s.score < 2)
    {
        s.boosting = false;
    }
    if (isShenJian && s.score < 15 && s.aiPhase != 1)
    {
        s.boosting = false;
    }
}

void NetBattle2DScene::applyMode(double dt)
{
    switch (mode_)
    {
    case Mode2D::Beacon:
        applyBeacon(dt);
        break;
    case Mode2D::Portal:
        applyPortals();
        applyPortalFood(dt);
        break;
    case Mode2D::Gravity:
        applyGravity(dt);
        break;
    default:
        break;
    }
}

void NetBattle2DScene::planNextCircle()
{
    double sa = 200 + stormPhase_ * 80;
    stormNextRadius_ = std::max(stormMinRadius_, stormRadius_ - sa);
    double mo = std::max(0.0, stormRadius_ - stormNextRadius_ - 10) * 0.85;
    stormNextCenter_ = stormCenter_ + FromAngle(RandRange(0, TWO_PI)) * RandRange(0, mo);
    stormNextCenter_.x = clampv(stormNextCenter_.x, stormNextRadius_ + 60, worldW_ - stormNextRadius_ - 60);
    stormNextCenter_.y = clampv(stormNextCenter_.y, stormNextRadius_ + 60, worldH_ - stormNextRadius_ - 60);
}

void NetBattle2DScene::applyStorm(double dt)
{
    stormPhaseTimer_ -= dt;
    if (stormPaused_)
    {
        if (stormPhaseTimer_ <= 0)
        {
            stormPaused_ = false;
            stormPhaseTimer_ = (stormRadius_ - stormNextRadius_) / std::max(1.0, 60.0 + stormPhase_ * 14.0);
        }
    }
    else
    {
        double spd = 60.0 + stormPhase_ * 14.0;
        stormRadius_ = std::max(stormNextRadius_, stormRadius_ - spd * dt);
        stormCenter_ = Lerp(stormCenter_, stormNextCenter_, ApproachFactor(1.8 + stormPhase_ * 0.3, dt));
        if (stormRadius_ <= stormNextRadius_ + 0.5 || stormPhaseTimer_ <= 0)
        {
            stormRadius_ = stormNextRadius_;
            stormCenter_ = stormNextCenter_;
            stormPaused_ = true;
            stormPhase_++;
            stormPhaseTimer_ = std::max(4.0, 16.0 - stormPhase_ * 2.0);
            planNextCircle();
        }
    }
    for (int i = 0; i < isize(); ++i)
    {
        if (!snakes_[i].alive)
        {
            continue;
        }
        double dist = std::sqrt(DistSq(snakes_[i].body[0], stormCenter_));
        if (dist > stormRadius_)
        {
            addScore(snakes_[i], -(8 + (dist - stormRadius_) * 0.05) * dt);
            if (snakes_[i].score <= 0.01)
            {
                killSnake(i, -1);
            }
        }
    }
}

void NetBattle2DScene::planFogNextCircle()
{
    double sa = 140 + fogStormPhase_ * 50;
    fogStormNextRadius_ = std::max(fogStormMinRadius_, fogStormRadius_ - sa);
    double mo = std::max(0.0, fogStormRadius_ - fogStormNextRadius_ - 10) * 0.80;
    fogStormNextCenter_ = fogStormCenter_ + FromAngle(RandRange(0, TWO_PI)) * RandRange(0, mo);
    fogStormNextCenter_.x = clampv(fogStormNextCenter_.x, fogStormNextRadius_ + 60, worldW_ - fogStormNextRadius_ - 60);
    fogStormNextCenter_.y = clampv(fogStormNextCenter_.y, fogStormNextRadius_ + 60, worldH_ - fogStormNextRadius_ - 60);
}

void NetBattle2DScene::applyFogStorm(double dt)
{
    fogStormPhaseTimer_ -= dt;
    if (fogStormPaused_)
    {
        if (fogStormPhaseTimer_ <= 0)
        {
            fogStormPaused_ = false;
            fogStormPhaseTimer_ = (fogStormRadius_ - fogStormNextRadius_) / std::max(1.0, 40.0 + fogStormPhase_ * 8.0);
        }
    }
    else
    {
        double spd = 40.0 + fogStormPhase_ * 8.0;
        fogStormRadius_ = std::max(fogStormNextRadius_, fogStormRadius_ - spd * dt);
        fogStormCenter_ = Lerp(fogStormCenter_, fogStormNextCenter_, ApproachFactor(1.2 + fogStormPhase_ * 0.2, dt));
        if (fogStormRadius_ <= fogStormNextRadius_ + 0.5 || fogStormPhaseTimer_ <= 0)
        {
            fogStormRadius_ = fogStormNextRadius_;
            fogStormCenter_ = fogStormNextCenter_;
            fogStormPaused_ = true;
            fogStormPhase_++;
            fogStormPhaseTimer_ = std::max(6.0, 24.0 - fogStormPhase_ * 2.5);
            planFogNextCircle();
        }
    }
    for (int i = 0; i < isize(); ++i)
    {
        if (!snakes_[i].alive)
        {
            continue;
        }
        double dist = std::sqrt(DistSq(snakes_[i].body[0], fogStormCenter_));
        if (dist > fogStormRadius_)
        {
            addScore(snakes_[i], -(5 + (dist - fogStormRadius_) * 0.03) * dt);
            if (snakes_[i].score <= 0.01)
            {
                killSnake(i, -1);
            }
        }
    }
}

void NetBattle2DScene::applyBeacon(double dt)
{
    beaconTimer_ -= dt;
    for (auto& s : snakes_)
    {
        if (!s.alive)
        {
            continue;
        }
        for (const auto& b : beacons_)
        {
            if (DistSq(s.body[0], b) <= 165.0 * 165.0)
            {
                addScore(s, 8.0 * dt);
            }
        }
    }
    if (beaconTimer_ <= 0 && !done_)
    {
        done_ = true;
        int bi = -1;
        double bs = -1;
        for (int i = 0; i < isize(); ++i)
        {
            if (snakes_[i].alive && snakes_[i].score > bs)
            {
                bs = snakes_[i].score;
                bi = i;
            }
        }
        const Snake2D* me = mySnake();
        if (me && me->alive && bi >= 0 && &snakes_[bi] == me)
        {
            won_ = true;
            msg_ = L"时间到，你的总分最高";
        }
        else
        {
            won_ = false;
            msg_ = L"时间到";
        }
    }
}

void NetBattle2DScene::applyPortalFood(double dt)
{
    portalFoodTimer_ += dt;
    if (portalFoodTimer_ >= 4.5)
    {
        portalFoodTimer_ = 0;
        for (const auto& pp : portals_)
        {
            addBigFood(pp.a + Vec2(RandRange(-35, 35), RandRange(-35, 35)));
            addBigFood(pp.b + Vec2(RandRange(-35, 35), RandRange(-35, 35)));
        }
    }
}

void NetBattle2DScene::applyFog(double)
{
    for (auto& s : snakes_)
    {
        if (!s.alive)
        {
            continue;
        }
        double shrink = std::sqrt(std::max(0.0, s.score)) * 8.0;
        s.visionRadius = clampv(fogBaseRadius_ - shrink, 280.0, 680.0);
    }
}

void NetBattle2DScene::applyGravity(double dt)
{
    for (auto& gw : gravWells_)
    {
        gw.pos.x += std::sin(elapsed_ * 0.35 + gw.strength * 0.01) * 20 * dt;
        gw.pos.y += std::cos(elapsed_ * 0.28 + gw.radius * 0.01) * 16 * dt;
        gw.pos.x = clampv(gw.pos.x, 100.0, worldW_ - 100.0);
        gw.pos.y = clampv(gw.pos.y, 100.0, worldH_ - 100.0);
    }
    for (int i = 0; i < isize(); ++i)
    {
        if (!snakes_[i].alive)
        {
            continue;
        }
        Vec2 head = snakes_[i].body[0];
        for (const auto& gw : gravWells_)
        {
            Vec2 delta = gw.pos - head;
            double dist = delta.length();
            if (dist < 28)
            {
                killSnake(i, -1);
                break;
            }
            if (dist < gw.radius && dist > 5)
            {
                double force = gw.strength * dt / (dist * 0.012 + 0.3);
                snakes_[i].body[0] += delta.normalized() * force;
                if (dist < gw.radius * 0.4)
                {
                    double torque = gw.strength * 0.0008 / (dist * 0.008 + 0.3) * dt;
                    snakes_[i].dir = RotateToward(snakes_[i].dir, (gw.pos - snakes_[i].body[0]).perp().normalized(), torque);
                }
            }
        }
    }
    gravFoodTimer_ += dt;
    if (gravFoodTimer_ >= 5.0)
    {
        gravFoodTimer_ = 0;
        for (const auto& gw : gravWells_)
        {
            for (int n = 0; n < 6; ++n)
            {
                double a = RandRange(0, TWO_PI);
                double r2 = RandRange(60, gw.radius * 0.6);
                Vec2 fp = gw.pos + Vec2(std::cos(a) * r2, std::sin(a) * r2);
                fp.x = clampv(fp.x, 30.0, worldW_ - 30.0);
                fp.y = clampv(fp.y, 30.0, worldH_ - 30.0);
                Food2D f;
                f.big = (n < 2);
                f.radius = f.big ? 8.8 : RandRange(2.5, 4.5);
                f.value = f.big ? 8 : 2;
                f.pos = fp;
                f.color = f.big ? RGB(255, 188, 60) : RGB(100, 210, 255);
                foods_.push_back(f);
            }
        }
    }
}

int NetBattle2DScene::chooseBrain(Mind2D) const
{
    return RandInt(0, 2);
}

std::vector<BotSpec2D> NetBattle2DScene::botPool() const
{
    return {
    {L"躲闪",Mind2D::Timid,RGB(80,170,255),0.70,1.80,1.00,0.55},
    {L"冲锋",Mind2D::Berserker,RGB(255,110,88),2.00,0.75,0.40,0.65},
    {L"拦截",Mind2D::Cutoff,RGB(255,155,68),1.60,0.95,0.55,0.85},
    {L"包抄",Mind2D::Encircler,RGB(238,178,58),1.50,1.00,0.50,0.95},
    {L"拾荒",Mind2D::Scavenger,RGB(178,118,255),0.80,1.10,2.00,0.55},
    {L"守区",Mind2D::Territorial,RGB(118,208,228),1.15,1.25,0.75,1.95} };
}

void NetBattle2DScene::generatePortals()
{
    portals_.clear();
    int count = RandInt(2, 3);
    for (int i = 0; i < count; ++i)
    {
        for (int att = 0; att < 500; ++att)
        {
            Vec2 a(RandRange(worldW_ * 0.1, worldW_ * 0.9), RandRange(worldH_ * 0.1, worldH_ * 0.9));
            Vec2 b(RandRange(worldW_ * 0.1, worldW_ * 0.9), RandRange(worldH_ * 0.1, worldH_ * 0.9));
            if (std::sqrt(DistSq(a, b)) < worldW_ * 0.25)
            {
                continue;
            }
            bool ok = true;
            for (const auto& pp : portals_)
            {
                if (std::sqrt(DistSq(a, pp.a)) < 400 || std::sqrt(DistSq(b, pp.b)) < 400)
                {
                    ok = false;
                    break;
                }
            }
            if (ok)
            {
                portals_.push_back({ a, b, i });
                break;
            }
        }
    }
}

bool NetBattle2DScene::canPlace(const Vec2& p, double minD, bool) const
{
    if (p.x < 100 || p.x > worldW_ - 100 || p.y < 100 || p.y > worldH_ - 100)
    {
        return false;
    }
    for (const auto& s : snakes_)
    {
        if (s.alive && DistSq(p, s.body[0]) < minD * minD)
        {
            return false;
        }
    }
    return true;
}

Vec2 NetBattle2DScene::findSpawn(bool, Vec2& iDir) const
{
    for (int att = 0; att < 3000; ++att)
    {
        Vec2 pos = randPos(380);
        iDir = (wCenter() - pos).normalized();
        if (canPlace(pos, 320, false))
        {
            return pos;
        }
    }
    iDir = FromAngle(RandRange(0, TWO_PI));
    return wCenter();
}

Snake2D NetBattle2DScene::makeSnake(const std::wstring& name, bool player, Mind2D mind, COLORREF baseCol, double aggr, double caut, double gre, double objBias, bool)
{
    Snake2D s;
    s.name = name;
    s.player = player;
    s.mind = mind;
    s.aggression = aggr;
    s.caution = caut;
    s.greed = gre;
    s.objBias = objBias;
    s.score = 18;
    s.brainLevel = player ? 3 : chooseBrain(mind);
    s.mistakeTimer = RandRange(5, 14);
    if (player)
    {
        s.skin = { baseCol, BlendColor(baseCol, RGB(0, 0, 0), 0.4), SkinPattern::Solid };
    }
    else
    {
        s.skin = RandomSkin();
    }
    syncShape(s);
    Vec2 pos = randPos(300);
    Vec2 dir = FromAngle(RandRange(0, TWO_PI));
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
        s.trail.push_back({ s.body[i], false });
    }
    return s;
}

void NetBattle2DScene::spawnReinf()
{
}

void NetBattle2DScene::hostInit()
{
    snakes_.clear();
    foods_.clear();
    beacons_.clear();
    portals_.clear();
    gravWells_.clear();
    nameToIdx_.clear();
    snakeNetNames_.clear();
    elapsed_ = 0;
    done_ = false;
    won_ = false;
    committed_ = false;
    spectating_ = false;
    resultInited_ = false;
    reinforceSerial_ = 0;
    portalFoodTimer_ = 0;
    broadcastTimer_ = 0;
    gravFoodTimer_ = 0;
    clientSendTimer_ = 0;
    skinSent_ = true;
    if (mode_ == Mode2D::Beacon)
    {
        beacons_.push_back(Vec2(worldW_ * 0.5, worldH_ * 0.5));
        beacons_.push_back(Vec2(worldW_ * 0.2, worldH_ * 0.3));
        beacons_.push_back(Vec2(worldW_ * 0.8, worldH_ * 0.7));
        beaconTimer_ = 180;
    }
    if (mode_ == Mode2D::Portal)
    {
        generatePortals();
    }
    if (mode_ == Mode2D::Gravity)
    {
        for (int i = 0; i < 5; ++i)
        {
            GravWell2D gw;
            gw.pos = Vec2(RandRange(worldW_ * 0.12, worldW_ * 0.88), RandRange(worldH_ * 0.12, worldH_ * 0.88));
            gw.strength = RandRange(130, 260);
            gw.radius = RandRange(400, 620);
            gravWells_.push_back(gw);
        }
    }
    const auto& names = NetClient::Get().playerList();
    numHumans_ = std::max(1, std::min((int)names.size(), 6));
    COLORREF pCols[] = { RGB(70,230,120),RGB(100,165,255),RGB(255,170,80),RGB(220,100,220),RGB(255,255,100),RGB(120,255,255) };
    for (int i = 0; i < numHumans_; ++i)
    {
        std::wstring wn(names[i].begin(), names[i].end());
        snakes_.push_back(makeSnake(wn, true, Mind2D::Player, pCols[i % 6], 1, 1, 1, 1));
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
    int total = (int)(RandInt(10, 14) * 0.75);
    int botN = std::min((int)pool.size(), total);
    auto snkNames = SnakeNames::GenerateUnique(botN + 2);
    int ni = 0;
    for (int i = 0; i < botN; ++i)
    {
        const auto& sp = pool[i % pool.size()];
        std::wstring bn = (ni < (int)snkNames.size()) ? snkNames[ni++] : SnakeNames::Generate();
        COLORREF col = sp.baseColor;
        double ag = sp.aggr;
        double ca = sp.caut;
        double gr = sp.greed;
        double ob = sp.objBias;
        int br = -1;
        if (SnakeNames::IsSpecial(bn))
        {
            col = RGB(255, 215, 60);
            ag = 2;
            ca = 2;
            gr = 2;
            ob = 1.5;
            br = 4;
        }
        Snake2D s = makeSnake(bn, false, sp.mind, col, ag, ca, gr, ob);
        if (br >= 0)
        {
            s.brainLevel = br;
        }
        if (SnakeNames::IsSpecial(bn))
        {
            s.skin = { RGB(255,215,60), RGB(200,160,30), SkinPattern::Gradient };
        }
        snakes_.push_back(s);
        snakeNetNames_.push_back("");
    }
    for (int i = 0; i < 300; ++i)
    {
        addSmallFood();
    }
    reinforceTimer_ = RandRange(22, 36);
    camera_ = snakes_[localIdx_].body[0];
    for (auto& sn : snakes_)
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
    for (auto& sn : snakes_)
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

void NetBattle2DScene::hostUpdate(App& app, double dt)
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
        Snake2D& s = snakes_[localIdx_];
        if (s.alive)
        {
            Vec2 mp = app.input().mousePos();
            Vec2 aim = mp - Vec2(VIEW_W * 0.5, WINDOW_H * 0.5);
            if (aim.lengthSq() > 16)
            {
                s.desiredDir = aim.normalized();
                s.dir = RotateToward(s.dir, s.desiredDir, 8.5 * dt);
            }
            s.boosting = app.input().leftDown() && s.score > 0.1;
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
    const Snake2D* target = nullptr;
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
        camera_ = Lerp(camera_, target->body[0], ApproachFactor(6.0, dt));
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
    if (!done_ && mode_ != Mode2D::Beacon && aliveCount() <= 1)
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

void NetBattle2DScene::hostProcessRemoteInput(const char* data, uint32_t len, const std::string& sender)
{
    if (len < sizeof(NetInput2D))
    {
        return;
    }
    NetInput2D inp;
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
    Snake2D& s = snakes_[idx];
    Vec2 d(inp.dirX, inp.dirY);
    if (d.lengthSq() > 0.01)
    {
        s.desiredDir = d.normalized();
        s.dir = s.desiredDir;
    }
    s.boosting = inp.boosting != 0 && s.score > 0.1;
}

void NetBattle2DScene::hostBroadcastState()
{
    BinWriter w;
    w.putU8(NET_STATE);
    serializeState(w);
    NetClient::Get().sendBinary(w);
}

void NetBattle2DScene::clientUpdate(App& app, double dt)
{
    if (app.input().pressed(VK_ESCAPE))
    {
        NetClient::Get().leaveRoom();
        app.openLobby();
        return;
    }
    clientSendTimer_ += dt;
    if (clientSendTimer_ >= 0.03)
    {
        clientSendTimer_ = 0;
        NetInput2D inp;
        inp.type = NET_INPUT;
        Vec2 mp = app.input().mousePos();
        Vec2 aim = mp - Vec2(VIEW_W * 0.5, WINDOW_H * 0.5);
        if (aim.lengthSq() > 16)
        {
            aim = aim.normalized();
        }
        else
        {
            aim = Vec2(1, 0);
        }
        inp.dirX = (float)aim.x;
        inp.dirY = (float)aim.y;
        inp.boosting = app.input().leftDown() ? 1 : 0;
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
    const Snake2D* target = nullptr;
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
        camera_ = Lerp(camera_, target->body[0], ApproachFactor(8.0, dt));
    }
    if (done_ && !committed_)
    {
        const Snake2D* me = mySnake();
        won_ = (me && me->alive);
        if (myDeathTime_ < 0)
        {
            myDeathTime_ = elapsed_;
        }
        committed_ = true;
    }
}

void NetBattle2DScene::clientApplyState(const char* data, uint32_t len)
{
    BinReader r(data, len);
    deserializeState(r);
}

void NetBattle2DScene::serializeState(BinWriter& w) const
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
        w.putF((float)s.dir.x);
        w.putF((float)s.dir.y);
        w.putF((float)s.score);
        w.putU16((uint16_t)s.kills);
        int cnt = (int)s.body.size();
        w.putU16((uint16_t)cnt);
        for (int i = 0; i < cnt; ++i)
        {
            w.putF((float)s.body[i].x);
            w.putF((float)s.body[i].y);
        }
        w.putU8(GetRValue(s.skin.primary));
        w.putU8(GetGValue(s.skin.primary));
        w.putU8(GetBValue(s.skin.primary));
        w.putU8(GetRValue(s.skin.secondary));
        w.putU8(GetGValue(s.skin.secondary));
        w.putU8(GetBValue(s.skin.secondary));
        w.putU8((uint8_t)s.skin.pattern);
        w.putF((float)s.radius);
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
        w.putF((float)f.radius);
        w.putU8(f.big ? 1 : 0);
        w.putU8(GetRValue(f.color));
        w.putU8(GetGValue(f.color));
        w.putU8(GetBValue(f.color));
    }
    w.putU8((uint8_t)beacons_.size());
    for (const auto& b : beacons_)
    {
        w.putF((float)b.x);
        w.putF((float)b.y);
    }
    w.putF((float)beaconTimer_);
    w.putU8((uint8_t)portals_.size());
    for (const auto& pp : portals_)
    {
        w.putF((float)pp.a.x);
        w.putF((float)pp.a.y);
        w.putF((float)pp.b.x);
        w.putF((float)pp.b.y);
        w.putU8((uint8_t)pp.colorIdx);
    }
    w.putU8((uint8_t)gravWells_.size());
    for (const auto& gw : gravWells_)
    {
        w.putF((float)gw.pos.x);
        w.putF((float)gw.pos.y);
        w.putF((float)gw.strength);
        w.putF((float)gw.radius);
    }
}

void NetBattle2DScene::deserializeState(BinReader& r)
{
    elapsed_ = r.getF();
    done_ = r.getU8() != 0;
    r.getU8();
    uint16_t sc = r.getU16();
    snakes_.resize(sc);
    snakeNetNames_.resize(sc);
    for (uint16_t i = 0; i < sc; ++i)
    {
        Snake2D& s = snakes_[i];
        s.alive = r.getU8() != 0;
        s.boosting = r.getU8() != 0;
        float hx = r.getF();
        float hy = r.getF();
        s.dir.x = r.getF();
        s.dir.y = r.getF();
        s.score = r.getF();
        s.kills = r.getU16();
        uint16_t bc = r.getU16();
        s.body.resize(bc);
        for (uint16_t j = 0; j < bc; ++j)
        {
            s.body[j].x = r.getF();
            s.body[j].y = r.getF();
        }
        if (!s.body.empty())
        {
            s.body[0].x = hx;
            s.body[0].y = hy;
        }
        uint8_t pr = r.getU8();
        uint8_t pg = r.getU8();
        uint8_t pb = r.getU8();
        uint8_t sr2 = r.getU8();
        uint8_t sg2 = r.getU8();
        uint8_t sb2 = r.getU8();
        s.skin.primary = RGB(pr, pg, pb);
        s.skin.secondary = RGB(sr2, sg2, sb2);
        s.skin.pattern = (SkinPattern)r.getU8();
        s.radius = r.getF();
        s.spacing = s.radius * 0.95;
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
        Food2D f;
        f.pos.x = r.getF();
        f.pos.y = r.getF();
        f.radius = r.getF();
        f.big = r.getU8() != 0;
        uint8_t cr = r.getU8();
        uint8_t cg = r.getU8();
        uint8_t cb = r.getU8();
        f.color = RGB(cr, cg, cb);
        f.value = f.big ? 8 : 2;
        foods_.push_back(f);
    }
    if (!r.eof())
    {
        uint8_t bc2 = r.getU8();
        beacons_.resize(bc2);
        for (uint8_t i = 0; i < bc2; ++i)
        {
            beacons_[i].x = r.getF();
            beacons_[i].y = r.getF();
        }
        beaconTimer_ = r.getF();
    }
    if (!r.eof())
    {
        uint8_t pc = r.getU8();
        portals_.resize(pc);
        for (uint8_t i = 0; i < pc; ++i)
        {
            portals_[i].a.x = r.getF();
            portals_[i].a.y = r.getF();
            portals_[i].b.x = r.getF();
            portals_[i].b.y = r.getF();
            portals_[i].colorIdx = r.getU8();
        }
    }
    if (!r.eof())
    {
        uint8_t gc = r.getU8();
        gravWells_.resize(gc);
        for (uint8_t i = 0; i < gc; ++i)
        {
            gravWells_[i].pos.x = r.getF();
            gravWells_[i].pos.y = r.getF();
            gravWells_[i].strength = r.getF();
            gravWells_[i].radius = r.getF();
        }
    }
}

void NetBattle2DScene::drawWorld() const
{
    setfillcolor(RGB(11, 16, 24));
    solidrectangle(0, 0, VIEW_W, WINDOW_H);
    setlinecolor(RGB(17, 26, 40));
    double grid = 130;
    double sx2 = std::floor((camera_.x - VIEW_W * 0.5) / grid) * grid;
    for (double x = sx2; x <= camera_.x + VIEW_W * 0.5 + grid; x += grid)
    {
        Vec2 a = toScr(Vec2(x, 0));
        if (a.x >= 0 && a.x <= VIEW_W)
        {
            line(iround(a.x), 0, iround(a.x), WINDOW_H);
        }
    }
    double sy2 = std::floor((camera_.y - WINDOW_H * 0.5) / grid) * grid;
    for (double y = sy2; y <= camera_.y + WINDOW_H * 0.5 + grid; y += grid)
    {
        Vec2 a = toScr(Vec2(0, y));
        if (a.y >= 0 && a.y <= WINDOW_H)
        {
            line(0, iround(a.y), VIEW_W, iround(a.y));
        }
    }
    Vec2 tl = toScr(Vec2(0, 0));
    Vec2 br = toScr(Vec2(worldW_, worldH_));
    setlinecolor(RGB(85, 55, 55));
    for (int t = 0; t < 3; ++t)
    {
        rectangle(iround(tl.x) - t, iround(tl.y) - t, iround(br.x) + t, iround(br.y) + t);
    }
    if (mode_ == Mode2D::Beacon)
    {
        for (const auto& b : beacons_)
        {
            Vec2 s = toScr(b);
            if (!onScr(s, 200))
            {
                continue;
            }
            setlinecolor(RGB(240, 205, 82));
            circle(iround(s.x), iround(s.y), 165);
            circle(iround(s.x), iround(s.y), 155);
            setfillcolor(RGB(255, 202, 75));
            solidcircle(iround(s.x), iround(s.y), 10);
        }
    }
    if (mode_ == Mode2D::Portal)
    {
        for (const auto& pp : portals_)
        {
            COLORREF wc = PortalColor(pp.colorIdx);
            for (int side = 0; side < 2; ++side)
            {
                Vec2 gp = (side == 0) ? pp.a : pp.b;
                Vec2 sg = toScr(gp);
                if (!onScr(sg, 100))
                {
                    continue;
                }
                setlinecolor(wc);
                circle(iround(sg.x), iround(sg.y), 36);
                circle(iround(sg.x), iround(sg.y), 48);
                setfillcolor(BlendColor(wc, RGB(0, 0, 0), 0.55));
                solidcircle(iround(sg.x), iround(sg.y), 14);
            }
        }
    }
    if (mode_ == Mode2D::Gravity)
    {
        for (const auto& gw : gravWells_)
        {
            Vec2 s = toScr(gw.pos);
            if (!onScr(s, gw.radius + 50))
            {
                continue;
            }
            for (int ring = 4; ring >= 0; --ring)
            {
                int a = 35 + ring * 18;
                setlinecolor(RGB(a / 2, a / 3, a));
                circle(iround(s.x), iround(s.y), iround(gw.radius * (0.2 + ring * 0.2)));
            }
            setfillcolor(RGB(200, 40, 60));
            solidcircle(iround(s.x), iround(s.y), 10);
            setfillcolor(RGB(255, 100, 120));
            solidcircle(iround(s.x), iround(s.y), 5);
            setlinecolor(RGB(255, 60, 60));
            circle(iround(s.x), iround(s.y), 18);
        }
    }
    for (const auto& f : foods_)
    {
        Vec2 s = toScr(f.pos);
        if (!onScr(s, 20))
        {
            continue;
        }
        setfillcolor(f.color);
        solidcircle(iround(s.x), iround(s.y), std::max(2, iround(f.radius)));
    }
    for (const auto& sn : snakes_)
    {
        if (!sn.alive || sn.body.empty())
        {
            continue;
        }
        double gapThresh = sn.spacing * 6;
        double gapThreshSq = gapThresh * gapThresh;
        bool hasGap = false;
        for (size_t i = 1; i < sn.body.size(); ++i)
        {
            if (DistSq(sn.body[i - 1], sn.body[i]) > gapThreshSq)
            {
                hasGap = true;
                break;
            }
        }
        if (!hasGap)
        {
            DrawSnake2D(sn.body, sn.radius, sn.skin, sn.dir, true, false, camera_, sn.anchor);
        }
        else
        {
            std::vector<Vec2> seg;
            size_t segStart = 0;
            seg.push_back(sn.body[0]);
            for (size_t i = 1; i < sn.body.size(); ++i)
            {
                if (DistSq(sn.body[i - 1], sn.body[i]) > gapThreshSq)
                {
                    if (seg.size() >= 2)
                    {
                        DrawSnake2D(seg, sn.radius, sn.skin, sn.dir, (segStart == 0), false, camera_, sn.anchor);
                    }
                    seg.clear();
                    segStart = i;
                }
                seg.push_back(sn.body[i]);
            }
            if (seg.size() >= 2)
            {
                DrawSnake2D(seg, sn.radius, sn.skin, sn.dir, false, false, camera_, sn.anchor);
            }
        }
    }
    if (mode_ == Mode2D::Fog)
    {
        const Snake2D* pl = mySnake();
        if (pl && pl->alive)
        {
            double vr = pl->visionRadius;
            Vec2 center(VIEW_W * 0.5, WINDOW_H * 0.5);
            setfillcolor(RGB(6, 8, 14));
            solidrectangle(0, 0, VIEW_W, std::max(0, iround(center.y - vr)));
            solidrectangle(0, std::min(WINDOW_H, iround(center.y + vr)), VIEW_W, WINDOW_H);
            for (int dy = iround(-vr); dy <= iround(vr); dy += 3)
            {
                int sy3 = iround(center.y) + dy;
                if (sy3 < 0 || sy3 >= WINDOW_H)
                {
                    continue;
                }
                double lr = std::sqrt(std::max(0.0, vr * vr - (double)dy * dy));
                int le = iround(center.x - lr);
                int re = iround(center.x + lr);
                if (le > 0)
                {
                    solidrectangle(0, sy3, le, sy3 + 3);
                }
                if (re < VIEW_W)
                {
                    solidrectangle(re, sy3, VIEW_W, sy3 + 3);
                }
            }
        }
    }
    setlinecolor(RGB(175, 190, 210));
    int cx = VIEW_W / 2;
    int cy = WINDOW_H / 2;
    line(cx - 10, cy, cx - 4, cy);
    line(cx + 4, cy, cx + 10, cy);
    line(cx, cy - 10, cx, cy - 4);
    line(cx, cy + 4, cx, cy + 10);
}

void NetBattle2DScene::drawMiniMap() const
{
    int mw = 200;
    int mh = 160;
    int mx = VIEW_W - mw - 14;
    int my = WINDOW_H - mh - 14;
    HUD_Box(mx, my, mw, mh, RGB(8, 12, 18), 0.55);
    setlinecolor(RGB(42, 65, 105));
    rectangle(mx, my, mx + mw, my + mh);
    HUD_Text(mx + 6, my + 4, 15, RGB(160, 180, 210), L"小地图");
    RECT map = MakeRect(mx + 6, my + 24, mw - 12, mh - 30);
    setfillcolor(RGB(12, 18, 26));
    solidrectangle(map.left, map.top, map.right, map.bottom);
    setlinecolor(RGB(50, 78, 118));
    rectangle(map.left, map.top, map.right, map.bottom);
    double mapW = map.right - map.left;
    double mapH = map.bottom - map.top;
    auto mini = [&](const Vec2& p)
        {
            return Vec2(map.left + (p.x / worldW_) * mapW, map.top + (p.y / worldH_) * mapH);
        };
    for (const auto& f : foods_)
    {
        if (!f.big)
        {
            continue;
        }
        Vec2 m = mini(f.pos);
        setfillcolor(RGB(255, 188, 60));
        solidcircle(iround(m.x), iround(m.y), 1);
    }
    if (mode_ == Mode2D::Beacon)
    {
        for (const auto& b : beacons_)
        {
            Vec2 m = mini(b);
            setfillcolor(RGB(255, 202, 75));
            solidcircle(iround(m.x), iround(m.y), 3);
        }
    }
    if (mode_ == Mode2D::Portal)
    {
        for (const auto& pp : portals_)
        {
            COLORREF wc = PortalColor(pp.colorIdx);
            Vec2 ma = mini(pp.a);
            Vec2 mb = mini(pp.b);
            setfillcolor(wc);
            solidcircle(iround(ma.x), iround(ma.y), 3);
            solidcircle(iround(mb.x), iround(mb.y), 3);
            setlinecolor(BlendColor(wc, RGB(0, 0, 0), 0.5));
            line(iround(ma.x), iround(ma.y), iround(mb.x), iround(mb.y));
        }
    }
    if (mode_ == Mode2D::Gravity)
    {
        for (const auto& gw : gravWells_)
        {
            Vec2 m = mini(gw.pos);
            setlinecolor(RGB(200, 50, 60));
            circle(iround(m.x), iround(m.y), 4);
            setfillcolor(RGB(200, 50, 60));
            solidcircle(iround(m.x), iround(m.y), 2);
        }
    }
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
    Vec2 cMin = camera_ - Vec2(VIEW_W * 0.5, WINDOW_H * 0.5);
    Vec2 cMax = camera_ + Vec2(VIEW_W * 0.5, WINDOW_H * 0.5);
    Vec2 va = mini(Vec2(clampv(cMin.x, 0.0, worldW_), clampv(cMin.y, 0.0, worldH_)));
    Vec2 vb = mini(Vec2(clampv(cMax.x, 0.0, worldW_), clampv(cMax.y, 0.0, worldH_)));
    setlinecolor(RGB(130, 170, 225));
    rectangle(iround(va.x), iround(va.y), iround(vb.x), iround(vb.y));
}

void NetBattle2DScene::drawHUD() const
{
    const Snake2D* me = mySnake();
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
    y += 24;
    HUD_Text(16, y, 17, RGB(110, 130, 168), isHost_ ? L"[主机]" : L"[客户端]");
    y += 22;
    if (mode_ == Mode2D::Beacon)
    {
        wchar_t buf[32];
        swprintf_s(buf, L"剩余 %d:%02d", (int)beaconTimer_ / 60, (int)beaconTimer_ % 60);
        COLORREF tc = beaconTimer_ > 30 ? RGB(240, 210, 90) : RGB(255, 95, 85);
        HUD_Text(16, y, 22, tc, buf);
        y += 26;
    }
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
        const Snake2D& s = snakes_[order[i]];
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
    HUD_TextCenter(VIEW_W / 2, WINDOW_H - 30, 17, RGB(90, 110, 145), L"联机对战 · 鼠标转向 · 左键冲刺 · ESC退出");
}

void NetBattle2DScene::drawResult() const
{
    const Snake2D* me = mySnake();
    std::vector<std::pair<std::wstring, std::wstring>> stats;
    stats.push_back({ L"模式", L"联机 · " + ModeName2D(mode_) });
    stats.push_back({ L"结果", won_ ? L"胜利" : L"阵亡" });
    if (me)
    {
        stats.push_back({ L"击杀数", std::to_wstring(me->kills) });
        stats.push_back({ L"最终得分", std::to_wstring((int)me->score) });
    }
    double survTime = (myDeathTime_ >= 0) ? myDeathTime_ : elapsed_;
    stats.push_back({ L"存活时间", ToWStr(survTime, 1) + L" 秒" });
    RECT box = DrawResultScreen(won_ ? L"胜利" : L"阵亡", won_ ? RGB(115, 252, 168) : RGB(252, 125, 125), stats, L"", true);
    const_cast<NetBattle2DScene*>(this)->resultBackRc_ = MakeRect((box.left + box.right) / 2 - 80, box.bottom - 58, 160, 44);
    const_cast<NetBattle2DScene*>(this)->resultInited_ = true;
}

std::unique_ptr<Scene> CreateNetBattle2DScene(Mode2D mode, bool isHost)
{
    return std::make_unique<NetBattle2DScene>(mode, isHost);
}