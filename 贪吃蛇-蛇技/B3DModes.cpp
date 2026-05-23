#include "B3DScene.h"

void Battle3DScene::applyMode(double dt)
{
    if (mode == Mode3D::Rings)
    {
        applyRings();
    }
    if (mode == Mode3D::Portal)
    {
        applyPortals();
        applyPortalFood(dt);
    }
}

void Battle3DScene::applyRings()
{
    for (size_t r = 0; r < rings.size(); ++r)
    {
        rings[r].y += std::sin(elapsed * 1.3 + (double)r) * 0.9;
        for (auto& s : snakes)
        {
            if (!s.alive)
            {
                continue;
            }
            if (DistSq(s.body[0], rings[r]) <= 72.0 * 72.0)
            {
                addScore(s, 6);
                s.ringBoostTimer = RING_BOOST_DUR;
                rings[r] = randPos(220);
                break;
            }
        }
    }
}

void Battle3DScene::applyPortalFood(double dt)
{
    portalFoodTimer += dt;
    if (portalFoodTimer >= 4.5)
    {
        portalFoodTimer = 0;
        for (const auto& pp : portals)
        {
            addBigFood(pp.a + Vec3(RandRange(-30, 30), RandRange(-30, 30), RandRange(-30, 30)));
            addBigFood(pp.b + Vec3(RandRange(-30, 30), RandRange(-30, 30), RandRange(-30, 30)));
        }
    }
}