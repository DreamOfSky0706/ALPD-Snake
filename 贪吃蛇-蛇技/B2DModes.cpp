#include "B2DScene.h"

void Battle2DScene::applyMode(double dt)
{
    switch (mode)
    {
    case Mode2D::Storm:
        applyStorm(dt);
        break;
    case Mode2D::Beacon:
        applyBeacon(dt);
        break;
    case Mode2D::Portal:
        applyPortals();
        applyPortalFood(dt);
        break;
    case Mode2D::Fog:
        applyFog(dt);
        applyFogStorm(dt);
        break;
    case Mode2D::Gravity:
        applyGravity(dt);
        break;
    default:
        break;
    }
}

void Battle2DScene::planNextCircle()
{
    double sa = 200 + stormPhase * 80;
    stormNextRadius = std::max(stormMinRadius, stormRadius - sa);
    double mo = std::max(0.0, stormRadius - stormNextRadius - 10) * 0.85;
    stormNextCenter = stormCenter + FromAngle(RandRange(0, TWO_PI)) * RandRange(0, mo);
    stormNextCenter.x = clampv(stormNextCenter.x, stormNextRadius + 60, worldW - stormNextRadius - 60);
    stormNextCenter.y = clampv(stormNextCenter.y, stormNextRadius + 60, worldH - stormNextRadius - 60);
}

void Battle2DScene::applyStorm(double dt)
{
    stormPhaseTimer -= dt;
    if (stormPaused)
    {
        if (stormPhaseTimer <= 0)
        {
            stormPaused = false;
            stormPhaseTimer = (stormRadius - stormNextRadius) / std::max(1.0, 60.0 + stormPhase * 14.0);
        }
    }
    else
    {
        double spd = 60.0 + stormPhase * 14.0;
        stormRadius = std::max(stormNextRadius, stormRadius - spd * dt);
        stormCenter = Lerp(stormCenter, stormNextCenter, ApproachFactor(1.8 + stormPhase * 0.3, dt));
        if (stormRadius <= stormNextRadius + 0.5 || stormPhaseTimer <= 0)
        {
            stormRadius = stormNextRadius;
            stormCenter = stormNextCenter;
            stormPaused = true;
            stormPhase++;
            stormPhaseTimer = std::max(4.0, 16.0 - stormPhase * 2.0);
            planNextCircle();
            for (int i = 0; i < 30; ++i)
            {
                Vec2 p = stormCenter + FromAngle(RandRange(0, TWO_PI)) * RandRange(0, stormRadius * 0.75);
                p.x = clampv(p.x, 40.0, worldW - 40.0);
                p.y = clampv(p.y, 40.0, worldH - 40.0);
                addSmallFoodAt(p);
            }
            for (int i = 0; i < 4; ++i)
            {
                Vec2 p = stormCenter + FromAngle(RandRange(0, TWO_PI)) * stormRadius * 0.85;
                p.x = clampv(p.x, 40.0, worldW - 40.0);
                p.y = clampv(p.y, 40.0, worldH - 40.0);
                addBigFood(p);
            }
        }
    }
    for (int i = 0; i < isize(); ++i)
    {
        if (!snakes[i].alive)
        {
            continue;
        }
        double dist = std::sqrt(DistSq(snakes[i].body[0], stormCenter));
        if (dist > stormRadius)
        {
            addScore(snakes[i], -(8.0 + (dist - stormRadius) * 0.05) * dt);
            if (snakes[i].score <= 0.01)
            {
                killSnake(i, -1);
            }
        }
    }
}

void Battle2DScene::planFogNextCircle()
{
    double sa = 140 + fogStormPhase * 50;
    fogStormNextRadius = std::max(fogStormMinRadius, fogStormRadius - sa);
    double mo = std::max(0.0, fogStormRadius - fogStormNextRadius - 10) * 0.80;
    fogStormNextCenter = fogStormCenter + FromAngle(RandRange(0, TWO_PI)) * RandRange(0, mo);
    fogStormNextCenter.x = clampv(fogStormNextCenter.x, fogStormNextRadius + 60, worldW - fogStormNextRadius - 60);
    fogStormNextCenter.y = clampv(fogStormNextCenter.y, fogStormNextRadius + 60, worldH - fogStormNextRadius - 60);
}

void Battle2DScene::applyFogStorm(double dt)
{
    fogStormPhaseTimer -= dt;
    if (fogStormPaused)
    {
        if (fogStormPhaseTimer <= 0)
        {
            fogStormPaused = false;
            fogStormPhaseTimer = (fogStormRadius - fogStormNextRadius) / std::max(1.0, 40.0 + fogStormPhase * 8.0);
        }
    }
    else
    {
        double spd = 40.0 + fogStormPhase * 8.0;
        fogStormRadius = std::max(fogStormNextRadius, fogStormRadius - spd * dt);
        fogStormCenter = Lerp(fogStormCenter, fogStormNextCenter, ApproachFactor(1.2 + fogStormPhase * 0.2, dt));
        if (fogStormRadius <= fogStormNextRadius + 0.5 || fogStormPhaseTimer <= 0)
        {
            fogStormRadius = fogStormNextRadius;
            fogStormCenter = fogStormNextCenter;
            fogStormPaused = true;
            fogStormPhase++;
            fogStormPhaseTimer = std::max(6.0, 24.0 - fogStormPhase * 2.5);
            planFogNextCircle();
            for (int i = 0; i < 20; ++i)
            {
                Vec2 p = fogStormCenter + FromAngle(RandRange(0, TWO_PI)) * RandRange(0, fogStormRadius * 0.7);
                p.x = clampv(p.x, 40.0, worldW - 40.0);
                p.y = clampv(p.y, 40.0, worldH - 40.0);
                addSmallFoodAt(p);
            }
        }
    }
    for (int i = 0; i < isize(); ++i)
    {
        if (!snakes[i].alive)
        {
            continue;
        }
        double dist = std::sqrt(DistSq(snakes[i].body[0], fogStormCenter));
        if (dist > fogStormRadius)
        {
            addScore(snakes[i], -(5.0 + (dist - fogStormRadius) * 0.03) * dt);
            if (snakes[i].score <= 0.01)
            {
                killSnake(i, -1);
            }
        }
    }
}

void Battle2DScene::applyBeacon(double dt)
{
    beaconTimer -= dt;
    for (auto& s : snakes)
    {
        if (!s.alive)
        {
            continue;
        }
        for (const auto& b : beacons)
        {
            if (DistSq(s.body[0], b) <= 165.0 * 165.0)
            {
                addScore(s, 8.0 * dt);
            }
        }
    }
    if (beaconTimer <= 0 && !done)
    {
        int bi = -1;
        double bs = -1;
        for (int i = 0; i < isize(); ++i)
        {
            if (snakes[i].alive && snakes[i].score > bs)
            {
                bs = snakes[i].score;
                bi = i;
            }
        }
        done = true;
        const Snake2D* p = playerSnake();
        if (p && p->alive && bi >= 0 && snakes[bi].player)
        {
            won = true;
            msg = L"时间到，你的总分最高";
        }
        else
        {
            won = false;
            msg = L"时间到";
            if (bi >= 0)
            {
                msg += L"，胜者: " + snakes[bi].name;
            }
        }
    }
}

void Battle2DScene::applyPortalFood(double dt)
{
    portalFoodTimer += dt;
    if (portalFoodTimer >= 4.5)
    {
        portalFoodTimer = 0;
        for (const auto& pp : portals)
        {
            addBigFood(pp.a + Vec2(RandRange(-35, 35), RandRange(-35, 35)));
            addBigFood(pp.b + Vec2(RandRange(-35, 35), RandRange(-35, 35)));
        }
    }
}

void Battle2DScene::applyFog(double)
{
    for (auto& s : snakes)
    {
        if (!s.alive)
        {
            continue;
        }
        double shrink = std::sqrt(std::max(0.0, s.score)) * 8.0;
        s.visionRadius = clampv(fogBaseRadius - shrink, 280.0, 680.0);
    }
}

void Battle2DScene::applyGravity(double dt)
{
    for (auto& gw : gravWells)
    {
        gw.pos.x += std::sin(elapsed * 0.35 + gw.strength * 0.01) * 20 * dt;
        gw.pos.y += std::cos(elapsed * 0.28 + gw.radius * 0.01) * 16 * dt;
        gw.pos.x = clampv(gw.pos.x, 100.0, worldW - 100.0);
        gw.pos.y = clampv(gw.pos.y, 100.0, worldH - 100.0);
    }
    if ((int)(elapsed * 2) % 10 == 0 && std::fmod(elapsed, 5.0) < dt * 2)
    {
        for (const auto& gw : gravWells)
        {
            addBigFood(gw.pos + Vec2(RandRange(-25, 25), RandRange(-25, 25)));
        }
    }
}