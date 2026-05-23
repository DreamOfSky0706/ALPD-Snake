#include "SnakeDraw.h"
#include "MathUtils.h"

namespace
{
    Vec2 CatmullRom(const Vec2& p0, const Vec2& p1, const Vec2& p2, const Vec2& p3, double t)
    {
        double t2 = t * t;
        double t3 = t2 * t;
        return Vec2(0.5 * ((2 * p1.x) + (-p0.x + p2.x) * t + (2 * p0.x - 5 * p1.x + 4 * p2.x - p3.x) * t2 + (-p0.x + 3 * p1.x - 3 * p2.x + p3.x) * t3), 0.5 * ((2 * p1.y) + (-p0.y + p2.y) * t + (2 * p0.y - 5 * p1.y + 4 * p2.y - p3.y) * t2 + (-p0.y + 3 * p1.y - 3 * p2.y + p3.y) * t3));
    }
}

void DrawSnake2D(const std::vector<Vec2>& body, double radius, const SkinDef& skin, const Vec2& dir, bool showEyes, bool showCrown, const Vec2& camera, bool anchor)
{
    if (body.size() < 2)
    {
        return;
    }
    auto toScr = [&](const Vec2& p)->Vec2
        {
            return Vec2(p.x - camera.x + VIEW_W * 0.5, p.y - camera.y + WINDOW_H * 0.5);
        };
    auto onS = [](const Vec2& s)
        {
            return s.x >= -40 && s.x <= VIEW_W + 40 && s.y >= -40 && s.y <= WINDOW_H + 40;
        };
    int total = static_cast<int>(body.size());
    for (int i = total - 1; i >= 0; --i)
    {
        double segT = total <= 1 ? 0.0 : static_cast<double>(i) / static_cast<double>(total - 1);
        COLORREF col = SkinColor(skin, i, total);
        col = BlendColor(col, RGB(14, 18, 26), segT * 0.42);
        double r = std::max(3.0, radius * (1.0 - segT * 0.22));
        if (i > 0 && i < total - 1)
        {
            int i0 = std::max(0, i - 1);
            int i2 = std::min(total - 1, i + 1);
            int i3 = std::min(total - 1, i + 2);
            Vec2 mid = CatmullRom(body[i0], body[i], body[i2], body[i3], 0.5);
            Vec2 sm = toScr(mid);
            if (onS(sm))
            {
                setfillcolor(col);
                solidcircle(iround(sm.x), iround(sm.y), std::max(2, iround(r - 0.5)));
            }
        }
        Vec2 s = toScr(body[i]);
        if (!onS(s))
        {
            continue;
        }
        setfillcolor(col);
        solidcircle(iround(s.x), iround(s.y), std::max(3, iround(r)));
        if (i == 0 && showEyes)
        {
            setlinecolor(RGB(240, 244, 255));
            circle(iround(s.x), iround(s.y), iround(r) + 2);
            Vec2 eyeOff = dir.perp() * (radius * 0.35);
            Vec2 eyeFwd = dir * (radius * 0.55);
            Vec2 le = s + eyeFwd + eyeOff;
            Vec2 re = s + eyeFwd - eyeOff;
            setfillcolor(RGB(255, 255, 255));
            solidcircle(iround(le.x), iround(le.y), std::max(2, iround(radius * 0.17)));
            solidcircle(iround(re.x), iround(re.y), std::max(2, iround(radius * 0.17)));
            setfillcolor(RGB(18, 18, 28));
            solidcircle(iround(le.x), iround(le.y), std::max(1, iround(radius * 0.08)));
            solidcircle(iround(re.x), iround(re.y), std::max(1, iround(radius * 0.08)));
            if (showCrown)
            {
                setlinecolor(RGB(255, 225, 105));
                circle(iround(s.x), iround(s.y), iround(r) + 5);
            }
            if (anchor)
            {
                setlinecolor(RGB(78, 210, 255));
                circle(iround(s.x), iround(s.y), iround(r) + 8);
            }
        }
    }
}
