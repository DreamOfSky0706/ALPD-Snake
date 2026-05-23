#pragma once
#include "Common.h"
#include "Vec.h"
#include <random>
#include <string>

inline double clampv(double v, double lo, double hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

inline int clampv(int v, int lo, int hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

inline int iround(double v)
{
    return static_cast<int>(std::round(v));
}

inline std::mt19937& GlobalRng()
{
    static std::mt19937 rng(std::random_device{}());
    return rng;
}

inline double RandRange(double lo, double hi)
{
    std::uniform_real_distribution<double> d(lo, hi);
    return d(GlobalRng());
}

inline int RandInt(int lo, int hi)
{
    std::uniform_int_distribution<int> d(lo, hi);
    return d(GlobalRng());
}

inline double Rand01()
{
    return RandRange(0.0, 1.0);
}

inline Vec2 FromAngle(double a)
{
    return { std::cos(a), std::sin(a) };
}

inline double AngleOf(const Vec2& v)
{
    return std::atan2(v.y, v.x);
}

inline double NormalizeAngle(double a)
{
    while (a > PI)
    {
        a -= TWO_PI;
    }
    while (a < -PI)
    {
        a += TWO_PI;
    }
    return a;
}

inline Vec2 RotateToward(const Vec2& cur, const Vec2& target, double maxRad)
{
    double ca = AngleOf(cur);
    double ta = AngleOf(target);
    double diff = NormalizeAngle(ta - ca);
    double step = clampv(diff, -maxRad, maxRad);
    return FromAngle(ca + step);
}

inline Vec3 SteerToward(const Vec3& cur, const Vec3& desired, double maxRad)
{
    Vec3 c = cur.normalized();
    Vec3 d = desired.normalized();
    Vec3 axis = Cross(c, d);
    double sinA = axis.length();
    double cosA = Dot(c, d);
    double angle = std::atan2(sinA, cosA);
    if (std::abs(angle) < 1e-8)
    {
        return c;
    }
    double step = clampv(angle, -maxRad, maxRad);
    if (sinA < 1e-8)
    {
        Vec3 perp = Cross(c, Vec3(0, 1, 0));
        if (perp.lengthSq() < 1e-8)
        {
            perp = Cross(c, Vec3(1, 0, 0));
        }
        axis = perp.normalized();
    }
    else
    {
        axis = axis * (1.0 / sinA);
    }
    double cs = std::cos(step);
    double sn = std::sin(step);
    double dot = Dot(axis, c);
    Vec3 cross = Cross(axis, c);
    return Vec3(c.x * cs + cross.x * sn + axis.x * dot * (1 - cs), c.y * cs + cross.y * sn + axis.y * dot * (1 - cs), c.z * cs + cross.z * sn + axis.z * dot * (1 - cs)).normalized();
}

inline Vec3 FromYawPitch(double yaw, double pitch)
{
    return { std::cos(pitch) * std::cos(yaw), std::sin(pitch), std::cos(pitch) * std::sin(yaw) };
}

inline Vec2 Lerp(const Vec2& a, const Vec2& b, double t)
{
    return a + (b - a) * t;
}

inline Vec3 Lerp(const Vec3& a, const Vec3& b, double t)
{
    return a + (b - a) * t;
}

inline double ApproachFactor(double rate, double dt)
{
    return 1.0 - std::exp(-rate * dt);
}

inline COLORREF BlendColor(COLORREF a, COLORREF b, double t)
{
    int r = static_cast<int>(GetRValue(a) * (1 - t) + GetRValue(b) * t);
    int g = static_cast<int>(GetGValue(a) * (1 - t) + GetGValue(b) * t);
    int bl = static_cast<int>(GetBValue(a) * (1 - t) + GetBValue(b) * t);
    return RGB(clampv(r, 0, 255), clampv(g, 0, 255), clampv(bl, 0, 255));
}

inline RECT MakeRect(int x, int y, int w, int h)
{
    return { x, y, x + w, y + h };
}

inline bool PtInRect2(const RECT& rc, const Vec2& p)
{
    return p.x >= rc.left && p.x <= rc.right && p.y >= rc.top && p.y <= rc.bottom;
}

inline std::wstring ToWStr(double v, int dec)
{
    wchar_t buf[64];
    if (dec == 0)
    {
        swprintf_s(buf, L"%.0f", v);
    }
    else if (dec == 1)
    {
        swprintf_s(buf, L"%.1f", v);
    }
    else
    {
        swprintf_s(buf, L"%.2f", v);
    }
    return buf;
}
