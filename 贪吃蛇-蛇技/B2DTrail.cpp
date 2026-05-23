#include "B2DScene.h"

Vec2 Battle2DScene::trailPointAt(const std::deque<TrailPt2D>& trail, double targetDist) const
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

void Battle2DScene::rebuildBodyFromTrail(Snake2D& s)
{
    for (int i = 1; i < (int)s.body.size(); ++i)
    {
        s.body[i] = trailPointAt(s.trail, i * s.spacing);
    }
}

void Battle2DScene::trimTrail(Snake2D& s)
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

void Battle2DScene::clampToWorld(Snake2D& s)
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
    if (h.x > worldW - margin)
    {
        h.x = worldW - margin;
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
    if (h.y > worldH - margin)
    {
        h.y = worldH - margin;
        if (s.dir.y > 0)
        {
            s.dir.y *= -0.3;
        }
    }
    s.dir = s.dir.normalized();
}

void Battle2DScene::moveSnake(Snake2D& s, double dt)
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
    if (s.anchor)
    {
        spd *= 0.78;
    }
    s.body[0] += s.dir * spd * dt;
    if (mode == Mode2D::Gravity)
    {
        for (const auto& gw : gravWells)
        {
            Vec2 delta = gw.pos - s.body[0];
            double dist = delta.length();
            if (dist < gw.radius && dist > 5)
            {
                double force = gw.strength * dt / (dist * 0.012 + 0.3);
                s.body[0] += delta.normalized() * force;
                if (dist < gw.radius * 0.4)
                {
                    double torque = gw.strength * 0.0008 / (dist * 0.008 + 0.3) * dt;
                    s.dir = RotateToward(s.dir, (gw.pos - s.body[0]).perp().normalized(), torque);
                }
                if (dist < 18)
                {
                    s.alive = false;
                    for (size_t k = 0; k < s.body.size(); k += 2)
                    {
                        addBigFood(s.body[k]);
                    }
                    for (int n = 0; n < 8; ++n)
                    {
                        addSmallFoodAt(s.body[0]);
                    }
                    return;
                }
            }
        }
    }
    clampToWorld(s);
    s.trail.push_front({ s.body[0], false });
    rebuildBodyFromTrail(s);
    trimTrail(s);
    syncShape(s);
}

void Battle2DScene::applyPortals()
{
    if (mode != Mode2D::Portal)
    {
        return;
    }
    for (auto& s : snakes)
    {
        if (!s.alive || s.portalCooldown > 0)
        {
            continue;
        }
        for (const auto& pp : portals)
        {
            double trigR = s.radius + 28;
            Vec2 off;
            bool triggered = false;
            if (DistSq(s.body[0], pp.a) <= trigR * trigR)
            {
                off = pp.b - pp.a;
                triggered = true;
            }
            else if (DistSq(s.body[0], pp.b) <= trigR * trigR)
            {
                off = pp.a - pp.b;
                triggered = true;
            }
            if (triggered)
            {
                s.body[0] += off;
                s.body[0] += s.dir * (trigR + 20);
                s.body[0].x = clampv(s.body[0].x, 20.0, worldW - 20.0);
                s.body[0].y = clampv(s.body[0].y, 20.0, worldH - 20.0);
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

Vec2 Battle2DScene::portalRoute(const Vec2& from, const Vec2& tgt) const
{
    if ((mode != Mode2D::Portal && mode != Mode2D::Fog) || portals.empty())
    {
        return Vec2();
    }
    double direct = std::sqrt(DistSq(from, tgt));
    Vec2 bestDir;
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