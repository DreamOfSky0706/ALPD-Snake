#include "DrawCore.h"

void DrawStr(int x, int y, int size, COLORREF c, const std::wstring& t)
{
    settextstyle(size, 0, L"Microsoft YaHei");
    settextcolor(c);
    outtextxy(x, y, t.c_str());
}

void DrawBold(int x, int y, int size, COLORREF c, const std::wstring& t)
{
    settextstyle(size, 0, L"Microsoft YaHei");
    settextcolor(c);
    outtextxy(x, y, t.c_str());
    outtextxy(x + 1, y, t.c_str());
}

void DrawCentered(const RECT& rc, int size, COLORREF c, const std::wstring& t)
{
    settextstyle(size, 0, L"Microsoft YaHei");
    settextcolor(c);
    int tw = textwidth(t.c_str());
    int th = textheight(t.c_str());
    outtextxy(rc.left + (rc.right - rc.left - tw) / 2, rc.top + (rc.bottom - rc.top - th) / 2, t.c_str());
}

void DrawCenteredX(int cx, int y, int size, COLORREF c, const std::wstring& t)
{
    settextstyle(size, 0, L"Microsoft YaHei");
    settextcolor(c);
    outtextxy(cx - textwidth(t.c_str()) / 2, y, t.c_str());
}

void DrawDivider(int x0, int x1, int y, COLORREF c)
{
    setlinecolor(c);
    line(x0, y, x1, y);
}

void DrawBar(int x, int y, int w, int h, double ratio, COLORREF fill, COLORREF bg)
{
    ratio = clampv(ratio, 0.0, 1.0);
    setfillcolor(bg);
    solidrectangle(x, y, x + w, y + h);
    if (ratio > 0.002)
    {
        setfillcolor(fill);
        solidrectangle(x, y, x + static_cast<int>(w * ratio), y + h);
    }
    setlinecolor(BlendColor(fill, RGB(255, 255, 255), 0.18));
    rectangle(x, y, x + w, y + h);
}

void DrawBtn(const RECT& rc, const std::wstring& t, bool hov, COLORREF accent, int fontSize)
{
    COLORREF fill = hov ? BlendColor(accent, RGB(255, 255, 255), 0.18) : BlendColor(accent, RGB(0, 0, 0), 0.45);
    COLORREF border = hov ? BlendColor(accent, RGB(255, 255, 255), 0.50) : BlendColor(accent, RGB(255, 255, 255), 0.12);
    setfillcolor(fill);
    solidrectangle(rc.left, rc.top, rc.right, rc.bottom);
    setlinecolor(border);
    rectangle(rc.left, rc.top, rc.right, rc.bottom);
    if (hov)
    {
        setlinecolor(BlendColor(accent, RGB(255, 255, 255), 0.40));
        line(rc.left + 1, rc.top, rc.right - 1, rc.top);
    }
    DrawCentered(rc, fontSize, RGB(232, 238, 252), t);
}

void DrawTriBtn(int cx, int cy, int sz, bool left, bool hov, COLORREF accent)
{
    COLORREF col = hov ? BlendColor(accent, RGB(255, 255, 255), 0.4) : BlendColor(accent, RGB(255, 255, 255), 0.12);
    POINT pts[3];
    if (left)
    {
        pts[0] = { cx - sz,cy };
        pts[1] = { cx + sz / 2,cy - sz };
        pts[2] = { cx + sz / 2,cy + sz };
    }
    else
    {
        pts[0] = { cx + sz,cy };
        pts[1] = { cx - sz / 2,cy - sz };
        pts[2] = { cx - sz / 2,cy + sz };
    }
    setfillcolor(col);
    solidpolygon(pts, 3);
    setlinecolor(hov ? RGB(255, 255, 255) : BlendColor(accent, RGB(255, 255, 255), 0.3));
    polygon(pts, 3);
}

void DrawPageBg()
{
    setfillcolor(RGB(12, 15, 24));
    solidrectangle(0, 0, WINDOW_W, WINDOW_H);
}

void DrawBackBtn(bool hov)
{
    RECT rc = MakeRect(24, WINDOW_H - 64, 110, 42);
    DrawBtn(rc, L"← 返回", hov, RGB(90, 100, 130), 20);
}