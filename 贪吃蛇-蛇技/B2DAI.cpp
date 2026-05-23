#include "B2DScene.h"
#include "App.h"
#include "SnakeNames.h"

Vec2 Battle2DScene::boundaryForce(const Vec2& h) const
{
    Vec2 out;
    auto push = [](double d)
        {
            double t = clampv((420.0 - d) / 420.0, 0.0, 1.0);
            return t * t * 4.0 + t * 1.0;
        };
    if (h.x < 420)
    {
        out.x += push(h.x);
    }
    if (h.x > worldW - 420)
    {
        out.x -= push(worldW - h.x);
    }
    if (h.y < 420)
    {
        out.y += push(h.y);
    }
    if (h.y > worldH - 420)
    {
        out.y -= push(worldH - h.y);
    }
    return out;
}

void Battle2DScene::updatePlayer(App& app, Snake2D& s, double dt)
{
    Vec2 mp = app.input().mousePos();
    Vec2 aim = mp - Vec2(VIEW_W * 0.5, WINDOW_H * 0.5);
    if (aim.lengthSq() > 16)
    {
        s.desiredDir = aim.normalized();
        s.dir = RotateToward(s.dir, s.desiredDir, TURN_RATE * dt);
    }
    s.anchor = false;
    s.boosting = app.input().leftDown() && s.score > 0.1;
}

Vec2 Battle2DScene::modeObjective(int idx)const
{
    Vec2 head = snakes[idx].body[0];
    if (mode == Mode2D::Beacon && !beacons.empty())
    {
        double best = 1e18;
        Vec2 bp = beacons[0];
        for (const auto& b : beacons)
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
    if (mode == Mode2D::Storm)
    {
        return stormCenter;
    }
    if (mode == Mode2D::Fog)
    {
        return fogStormCenter;
    }
    return wCenter();
}

void Battle2DScene::updateAlliances(double dt)
{
    int leader = -1;
    double maxSc = 0;
    for (int i = 0; i < isize(); ++i)
    {
        if (snakes[i].alive && snakes[i].score > maxSc)
        {
            maxSc = snakes[i].score;
            leader = i;
        }
    }
    for (int i = 0; i < isize(); ++i)
    {
        Snake2D& s = snakes[i];
        if (!s.alive || s.player)
        {
            continue;
        }
        s.allyTimer -= dt;
        if (s.allyTimer > 0)
        {
            continue;
        }
        s.allyTimer = RandRange(8, 18);
        s.allyWith = -1;
        if (leader >= 0 && snakes[leader].score > s.score * 1.5 && s.brainLevel >= 1)
        {
            for (int j = 0; j < isize(); ++j)
            {
                if (j == i || !snakes[j].alive || snakes[j].player)
                {
                    continue;
                }
                if (snakes[j].score < maxSc * 0.8 && std::sqrt(DistSq(s.body[0], snakes[j].body[0])) < 900)
                {
                    s.allyWith = j;
                    break;
                }
            }
        }
    }
}

void Battle2DScene::updateAI(int index, double dt)
{
    Snake2D& s = snakes[index];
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
            if (j == index || !snakes[j].alive)
            {
                continue;
            }
            double dist = std::sqrt(DistSq(head, snakes[j].body[0]));
            if (snakes[j].score < myScore * 0.8)
            {
                ++smallerCount;
            }
            if (snakes[j].score > myScore * 1.3)
            {
                ++biggerCount;
            }
            if (dist < 300 && snakes[j].score > myScore * 1.2)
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
    for (const auto& f : foods)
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
        if (!snakes[j].alive || j == index)
        {
            continue;
        }
        if (snakes[j].boosting)
        {
            Vec2 toMe = head - snakes[j].body[0];
            double dist = toMe.length();
            if (dist < 400 && dist > 5)
            {
                double dot = Dot(snakes[j].dir, (head - snakes[j].body[0]).normalized());
                if (dot > 0.6)
                {
                    Vec2 perp = toMe.perp().normalized();
                    incomingBoostDodge += perp * (3.0 / (dist * 0.01 + 0.1));
                }
            }
        }
        for (size_t k = 0; k < snakes[j].body.size(); k += 2)
        {
            Vec2 away = head - snakes[j].body[k];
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
        if (j == index || !snakes[j].alive)
        {
            continue;
        }
        double dist = std::sqrt(DistSq(head, snakes[j].body[0]));
        if (dist > visionR)
        {
            continue;
        }
        double scoreRatio = snakes[j].score / std::max(1.0, s.score);
        double maxRatio = isShenJian ? 1.5 : (0.9 + s.aggression * 0.15);
        if (scoreRatio < maxRatio && dist < preyDist)
        {
            preyDist = dist;
            preyIdx = j;
        }
    }
    if (preyIdx >= 0)
    {
        directAtk = (snakes[preyIdx].body[0] - head).normalized();
    }
    Vec2 encircleF;
    if (s.aiPhase == 2 && preyIdx >= 0)
    {
        s.encircleTarget = preyIdx;
        Vec2 toPrey = snakes[preyIdx].body[0] - head;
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
    Vec2 boundary = [&]()
        {
            Vec2 out;
            auto push = [](double d)
                {
                    double t = clampv((420.0 - d) / 420.0, 0.0, 1.0);
                    return t * t * 4 + t;
                };
            if (head.x < 420)
            {
                out.x += push(head.x);
            }
            if (head.x > worldW - 420)
            {
                out.x -= push(worldW - head.x);
            }
            if (head.y < 420)
            {
                out.y += push(head.y);
            }
            if (head.y > worldH - 420)
            {
                out.y -= push(worldH - head.y);
            }
            return out;
        }();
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
    if (mode == Mode2D::Storm)
    {
        objF = (stormCenter - head).normalized();
        objW = 2.5;
    }
    else if (mode == Mode2D::Beacon && !beacons.empty())
    {
        double best = 1e18;
        Vec2 bp;
        for (const auto& b : beacons)
        {
            double d = DistSq(head, b);
            if (d < best)
            {
                best = d;
                bp = b;
            }
        }
        objF = (bp - head).normalized();
        objW = 1.8;
    }
    else if (mode == Mode2D::Fog)
    {
        objF = (fogStormCenter - head).normalized();
        objW = 1.5;
    }
    Vec2 portalF = portalRoute(head, (preyIdx >= 0) ? snakes[preyIdx].body[0] : s.wanderTarget);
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
        double sn = std::sin(angle);
        desired = Vec2(desired.x * cs - desired.y * sn, desired.x * sn + desired.y * cs);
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