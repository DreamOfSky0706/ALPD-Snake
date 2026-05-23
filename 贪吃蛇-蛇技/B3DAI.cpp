#include "B3DScene.h"
#include "App.h"

Vec3 Battle3DScene::boundaryF(const Vec3& h)const
{
    Vec3 out;
    auto push = [](double d)
        {
            double t = clampv((320.0 - d) / 320.0, 0.0, 1.0);
            return t * t * 4.2 + t * 1.0;
        };
    if (h.x < -boxX + 320)
    {
        out.x += push(h.x + boxX);
    }
    if (h.x > boxX - 320)
    {
        out.x -= push(boxX - h.x);
    }
    if (h.y < -boxY + 260)
    {
        out.y += push(h.y + boxY);
    }
    if (h.y > boxY - 260)
    {
        out.y -= push(boxY - h.y);
    }
    if (h.z < -boxZ + 320)
    {
        out.z += push(h.z + boxZ);
    }
    if (h.z > boxZ - 320)
    {
        out.z -= push(boxZ - h.z);
    }
    return out;
}

void Battle3DScene::updatePlayer(App& app, Snake3D& p, double dt)
{
    Vec3 wish;
    if (app.input().down('W'))
    {
        wish += camFwd;
    }
    if (app.input().down('S'))
    {
        wish -= camFwd;
    }
    if (app.input().down('D'))
    {
        wish += camRight;
    }
    if (app.input().down('A'))
    {
        wish -= camRight;
    }
    if (wish.lengthSq() > 1e-6)
    {
        p.desiredDir = wish.normalized();
    }
    p.dir = SteerToward(p.dir, p.desiredDir, 2.95 * dt);
    p.boosting = (app.input().leftDown() || app.input().down(VK_SHIFT)) && p.score > 0.1;
}

Vec3 Battle3DScene::modeObj(int idx)const
{
    Vec3 head = snakes[idx].body[0];
    if (mode == Mode3D::Rings && !rings.empty())
    {
        double best = 1e18;
        Vec3 bp = rings[0];
        for (const auto& r : rings)
        {
            double d = DistSq(head, r);
            if (d < best)
            {
                best = d;
                bp = r;
            }
        }
        return bp;
    }
    if (mode == Mode3D::Portal && !portals.empty())
    {
        double best = 1e18;
        Vec3 bp = portals[0].a;
        for (const auto& pp : portals)
        {
            double da = DistSq(head, pp.a);
            double db = DistSq(head, pp.b);
            double mn = std::min(da, db);
            if (mn < best)
            {
                best = mn;
                bp = (da < db) ? pp.a : pp.b;
            }
        }
        return bp;
    }
    return Vec3(std::cos(elapsed * 0.2 + idx) * 160, snakes[idx].altBias * 0.4, std::sin(elapsed * 0.2 + idx) * 160);
}

Tactic3D Battle3DScene::chooseTactic(const Snake3D& s, int preyIdx, double preyDist, int threatIdx, double threatDist, double bMag, bool hasBig)const
{
    if (bMag > 1.1)
    {
        return Tactic3D::Flee;
    }
    if (threatIdx != -1 && threatDist < 240 * s.caution)
    {
        return Tactic3D::Flee;
    }
    if (mode == Mode3D::Rings && Rand01() < 0.20)
    {
        return Tactic3D::Hold;
    }
    switch (s.mind)
    {
    case Mind3D::Timid:
        return hasBig ? Tactic3D::Forage : Tactic3D::Hold;
    case Mind3D::Scavenger:
        return hasBig ? Tactic3D::Forage : (preyDist < 260 ? Tactic3D::Cutoff : Tactic3D::Hold);
    case Mind3D::Territorial:
        return preyDist < 380 ? Tactic3D::Cutoff : Tactic3D::Hold;
    case Mind3D::Ambusher:
        return preyIdx == -1 ? Tactic3D::Hold : Tactic3D::Ambush;
    case Mind3D::Encircler:
        return preyIdx == -1 ? Tactic3D::Hold : Tactic3D::Orbit;
    case Mind3D::Cutoff:
        return preyIdx == -1 ? Tactic3D::Forage : Tactic3D::Cutoff;
    case Mind3D::Berserker:
        return preyIdx == -1 ? Tactic3D::Forage : Tactic3D::Pursue;
    default:
        return Tactic3D::Forage;
    }
}

void Battle3DScene::updateAI(int idx, double dt)
{
    Snake3D& s = snakes[idx];
    Vec3 head = s.body[0];
    bool isShenJian = (s.name == L"沈坚");
    double turnMul = isShenJian ? 8.0 : (1.8 + s.brainLevel * 1.2);
    double visionR = isShenJian ? 900.0 : (350 + s.brainLevel * 70);
    double boostThresh = isShenJian ? 4.0 : (10.0 + (3 - s.brainLevel) * 4.0);
    Vec3 foodF;
    Vec3 bigFoodF;
    double bestF = -1;
    double bestBig = -1;
    for (const auto& f : foods)
    {
        Vec3 d = f.pos - head;
        double dist = std::sqrt(d.lengthSq() + 1);
        if (dist > visionR)
        {
            continue;
        }
        double des = (f.big ? 22 : 7) / dist;
        if (isShenJian && f.big)
        {
            des *= 3.0;
        }
        if (des > bestF)
        {
            bestF = des;
            foodF = d.normalized();
        }
        if (f.big && des > bestBig)
        {
            bestBig = des;
            bigFoodF = d.normalized();
        }
    }
    Vec3 danger;
    for (int j = 0; j < isize(); ++j)
    {
        if (!snakes[j].alive || j == idx)
        {
            continue;
        }
        for (size_t k = 0; k < snakes[j].body.size(); k += 3)
        {
            Vec3 away = head - snakes[j].body[k];
            double dist = std::sqrt(away.lengthSq() + 1e-6);
            double react = 200 + s.radius * 4;
            if (isShenJian)
            {
                react += 100;
            }
            if (dist < react)
            {
                danger += away / dist * ((react - dist) / react) * 1.8;
            }
        }
    }
    Vec3 directAtk;
    int preyIdx = -1;
    double preyDist = 1e18;
    for (int j = 0; j < isize(); ++j)
    {
        if (j == idx || !snakes[j].alive)
        {
            continue;
        }
        double dist = std::sqrt(DistSq(head, snakes[j].body[0]));
        if (dist > visionR)
        {
            continue;
        }
        double maxRatio = isShenJian ? 1.4 : 0.95;
        if (snakes[j].score / std::max(1.0, s.score) < maxRatio && dist < preyDist)
        {
            preyDist = dist;
            preyIdx = j;
        }
    }
    if (preyIdx >= 0)
    {
        directAtk = (snakes[preyIdx].body[0] - head).normalized();
    }
    Vec3 boundary = [&]()
        {
            Vec3 o;
            auto p = [](double d)
                {
                    double t = clampv((320 - d) / 320, 0.0, 1.0);
                    return t * t * 4.2 + t;
                };
            if (head.x < -boxX + 320)
            {
                o.x += p(head.x + boxX);
            }
            if (head.x > boxX - 320)
            {
                o.x -= p(boxX - head.x);
            }
            if (head.y < -boxY + 260)
            {
                o.y += p(head.y + boxY);
            }
            if (head.y > boxY - 260)
            {
                o.y -= p(boxY - head.y);
            }
            if (head.z < -boxZ + 320)
            {
                o.z += p(head.z + boxZ);
            }
            if (head.z > boxZ - 320)
            {
                o.z -= p(boxZ - head.z);
            }
            return o;
        }();
    bool hunting = (preyIdx >= 0 && s.score > 20 && preyDist < 500);
    if (isShenJian && preyIdx >= 0 && s.score > 10)
    {
        hunting = true;
    }
    Vec3 desired;
    if (hunting)
    {
        desired = directAtk * 4 + foodF * 0.6 + danger * 1.5 + boundary * 5;
        s.boosting = preyDist < (isShenJian ? 400 : 280) && s.score > boostThresh && Dot(s.dir, directAtk) > 0.65;
    }
    else
    {
        desired = foodF * 2.5 + bigFoodF * 2 + danger * 2.5 + boundary * 5;
        s.boosting = false;
    }
    if (desired.lengthSq() < 1e-8)
    {
        desired = s.dir;
    }
    if (!isShenJian && RandRange(0, 1) < 0.008)
    {
        Vec3 rnd(RandRange(-1, 1), RandRange(-0.5, 0.5), RandRange(-1, 1));
        desired = desired + rnd * 2;
    }
    s.desiredDir = desired.normalized();
    s.dir = SteerToward(s.dir, s.desiredDir, turnMul * dt);
    if (s.score < 2)
    {
        s.boosting = false;
    }
}
