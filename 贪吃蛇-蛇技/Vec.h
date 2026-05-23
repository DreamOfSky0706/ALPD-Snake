#pragma once
#include <cmath>

struct Vec2
{
    double x{};
    double y{};
    Vec2() = default;
    Vec2(double x_, double y_) : x(x_), y(y_)
    {
    }
    Vec2 operator+(const Vec2& o) const
    {
        return { x + o.x, y + o.y };
    }
    Vec2 operator-(const Vec2& o) const
    {
        return { x - o.x, y - o.y };
    }
    Vec2 operator*(double s) const
    {
        return { x * s, y * s };
    }
    Vec2 operator/(double s) const
    {
        return { x / s, y / s };
    }
    Vec2& operator+=(const Vec2& o)
    {
        x += o.x;
        y += o.y;
        return *this;
    }
    Vec2& operator-=(const Vec2& o)
    {
        x -= o.x;
        y -= o.y;
        return *this;
    }
    Vec2& operator*=(double s)
    {
        x *= s;
        y *= s;
        return *this;
    }
    double length() const
    {
        return std::sqrt(x * x + y * y);
    }
    double lengthSq() const
    {
        return x * x + y * y;
    }
    Vec2 normalized() const
    {
        double l = length();
        return l > 1e-12 ? Vec2(x / l, y / l) : Vec2(1, 0);
    }
    Vec2 perp() const
    {
        return { -y, x };
    }
};

inline double Dot(const Vec2& a, const Vec2& b)
{
    return a.x * b.x + a.y * b.y;
}

inline double DistSq(const Vec2& a, const Vec2& b)
{
    return (a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y);
}

struct Vec3
{
    double x{};
    double y{};
    double z{};
    Vec3() = default;
    Vec3(double x_, double y_, double z_) : x(x_), y(y_), z(z_)
    {
    }
    Vec3 operator+(const Vec3& o) const
    {
        return { x + o.x, y + o.y, z + o.z };
    }
    Vec3 operator-(const Vec3& o) const
    {
        return { x - o.x, y - o.y, z - o.z };
    }
    Vec3 operator*(double s) const
    {
        return { x * s, y * s, z * s };
    }
    Vec3 operator/(double s) const
    {
        return { x / s, y / s, z / s };
    }
    Vec3& operator+=(const Vec3& o)
    {
        x += o.x;
        y += o.y;
        z += o.z;
        return *this;
    }
    Vec3& operator-=(const Vec3& o)
    {
        x -= o.x;
        y -= o.y;
        z -= o.z;
        return *this;
    }
    Vec3& operator*=(double s)
    {
        x *= s;
        y *= s;
        z *= s;
        return *this;
    }
    Vec3 operator-() const
    {
        return { -x,-y,-z };
    }
    double length() const
    {
        return std::sqrt(x * x + y * y + z * z);
    }
    double lengthSq() const
    {
        return x * x + y * y + z * z;
    }
    Vec3 normalized() const
    {
        double l = length();
        return l > 1e-12 ? Vec3(x / l, y / l, z / l) : Vec3(1, 0, 0);
    }
};

inline double Dot(const Vec3& a, const Vec3& b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

inline Vec3 Cross(const Vec3& a, const Vec3& b)
{
    return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x };
}

inline double DistSq(const Vec3& a, const Vec3& b)
{
    return (a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z);
}