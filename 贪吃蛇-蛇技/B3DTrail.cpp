#include "B3DScene.h"

Vec3 Battle3DScene::trailPointAt(const std::deque<TrailPt3D>& trail, double targetDist)const
{
    if (trail.empty())
    {
        return{};
    }
    double walked = 0;
    for (size_t i = 0; i + 1 < trail.size(); ++i)
    {
        if (trail[i].jump)
        {
            continue;
        }
        double segLen = (trail[i + 1].pos - trail[i].pos).length();
        if (walked + segLen >= targetDist)
        {
            double rem = targetDist - walked;
            double t = segLen > 1e-9 ? rem / segLen : 0;
            return Lerp(trail[i].pos, trail[i + 1].pos, clampv(t, 0.0, 1.0));
        }
        walked += segLen;
    }
    return trail.back().pos;
}

void Battle3DScene::rebuildBodyFromTrail(Snake3D& s)
{
    for (int i = 1; i < (int)s.body.size(); ++i)
    {
        s.body[i] = trailPointAt(s.trail, i * s.spacing);
    }
}

void Battle3DScene::trimTrail(Snake3D& s)
{
    double maxDist = s.body.size() * s.spacing + s.spacing * 12;
    double walked = 0;
    size_t keepTo = s.trail.size();
    for (size_t i = 0; i + 1 < s.trail.size(); ++i)
    {
        if (!s.trail[i].jump)
        {
            walked += (s.trail[i + 1].pos - s.trail[i].pos).length();
        }
        if (walked > maxDist)
        {
            keepTo = i + 2;
            break;
        }
    }
    while (s.trail.size() > keepTo && s.trail.size() > 60)
    {
        s.trail.pop_back();
    }
}

void Battle3DScene::clampToBox(Snake3D& s)
{
    Vec3& h = s.body[0];
    double m = s.radius + 2;
    if (h.x < -boxX + m)
    {
        h.x = -boxX + m;
        if (s.dir.x < 0)
        {
            s.dir.x *= -0.3;
        }
    }
    if (h.x > boxX - m)
    {
        h.x = boxX - m;
        if (s.dir.x > 0)
        {
            s.dir.x *= -0.3;
        }
    }
    if (h.y < -boxY + m)
    {
        h.y = -boxY + m;
        if (s.dir.y < 0)
        {
            s.dir.y *= -0.3;
        }
    }
    if (h.y > boxY - m)
    {
        h.y = boxY - m;
        if (s.dir.y > 0)
        {
            s.dir.y *= -0.3;
        }
    }
    if (h.z < -boxZ + m)
    {
        h.z = -boxZ + m;
        if (s.dir.z < 0)
        {
            s.dir.z *= -0.3;
        }
    }
    if (h.z > boxZ - m)
    {
        h.z = boxZ - m;
        if (s.dir.z > 0)
        {
            s.dir.z *= -0.3;
        }
    }
    s.dir = s.dir.normalized();
}

void Battle3DScene::moveSnake(Snake3D& s, double dt)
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
    s.trail.push_front({ s.body[0],false });
    rebuildBodyFromTrail(s);
    trimTrail(s);
    syncShape(s);
}

void Battle3DScene::applyPortals()
{
    if (mode != Mode3D::Portal)
    {
        return;
    }
    for (auto& s : snakes)
    {
        if (!s.alive)
        {
            continue;
        }
        if (s.portalCooldown > 0)
        {
            continue;
        }
        for (int pi = 0; pi < (int)portals.size(); ++pi)
        {
            const auto& pp = portals[pi];
            double trigR = s.radius + PORTAL_TRIG_R;
            Vec3 offset;
            bool triggered = false;
            Vec3 exitNorm;
            if (DistSq(s.body[0], pp.a) <= trigR * trigR)
            {
                offset = pp.b - pp.a;
                triggered = true;
                exitNorm = pp.bNorm;
            }
            else if (DistSq(s.body[0], pp.b) <= trigR * trigR)
            {
                offset = pp.a - pp.b;
                triggered = true;
                exitNorm = pp.aNorm;
            }
            if (triggered)
            {
                s.body[0] += offset;
                double pushDist = trigR + 40;
                s.body[0] += exitNorm * pushDist;
                s.body[0].x = clampv(s.body[0].x, -boxX + 20.0, boxX - 20.0);
                s.body[0].y = clampv(s.body[0].y, -boxY + 20.0, boxY - 20.0);
                s.body[0].z = clampv(s.body[0].z, -boxZ + 20.0, boxZ - 20.0);
                s.trail.push_front({ s.body[0],true });
                rebuildBodyFromTrail(s);
                s.portalCooldown = 1.5;
                break;
            }
        }
    }
}

Vec3 Battle3DScene::portalRoute(const Vec3& from, const Vec3& tgt)const
{
    if (mode != Mode3D::Portal || portals.empty())
    {
        return Vec3();
    }
    double direct = std::sqrt(DistSq(from, tgt));
    Vec3 bestDir;
    double best = direct;
    for (const auto& pp : portals)
    {
        double ra = std::sqrt(DistSq(from, pp.a)) + 60 + std::sqrt(DistSq(pp.b, tgt));
        double rb = std::sqrt(DistSq(from, pp.b)) + 60 + std::sqrt(DistSq(pp.a, tgt));
        if (ra + 160 < best)
        {
            best = ra;
            bestDir = (pp.a - from).normalized();
        }
        if (rb + 160 < best)
        {
            best = rb;
            bestDir = (pp.b - from).normalized();
        }
    }
    return bestDir;
}