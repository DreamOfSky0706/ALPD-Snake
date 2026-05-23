#include "B3DScene.h"
#include "App.h"

void Battle3DScene::rebuildCamBasis()
{
    camFwd = FromYawPitch(camYaw, camPitch).normalized();
    Vec3 right = Cross(camFwd, wUp());
    if (right.lengthSq() < 1e-8)
    {
        right = Vec3(0, 0, 1);
    }
    camRight = right.normalized();
    camUp = Cross(camRight, camFwd).normalized();
}

void Battle3DScene::updateCamLook(App& app)
{
    Vec2 md = app.input().mouseDelta();
    camYaw += md.x * 0.0035;
    camPitch -= md.y * 0.0026;
    camPitch = clampv(camPitch, -1.18, 1.18);
    rebuildCamBasis();
}

void Battle3DScene::updateCamPlace(const Snake3D& p, double dt)
{
    Vec3 ft = p.body[0] + Vec3(0, p.radius * 0.35, 0);
    camFocus = Lerp(camFocus, ft, ApproachFactor(firstPerson ? 16.0 : 10.0, dt));
    if (firstPerson)
    {
        camPos = camFocus;
    }
    else
    {
        Vec3 desired = camFocus - camFwd * 300;
        desired.x = clampv(desired.x, -boxX + 10.0, boxX - 10.0);
        desired.y = clampv(desired.y, -boxY + 10.0, boxY - 10.0);
        desired.z = clampv(desired.z, -boxZ + 10.0, boxZ - 10.0);
        camPos = Lerp(camPos, desired, ApproachFactor(9.0, dt));
    }
}

Battle3DScene::Proj Battle3DScene::project(const Vec3& p)const
{
    Vec3 rel = p - camPos;
    double cx = Dot(rel, camRight);
    double cy = Dot(rel, camUp);
    double cz = Dot(rel, camFwd);
    if (cz <= 8)
    {
        return{};
    }
    double focal = 760;
    return{ true,VIEW_W * 0.5 + cx * focal / cz,WINDOW_H * 0.5 - cy * focal / cz,focal / cz,cz };
}