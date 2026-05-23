#include "Overlay.h"
#include "DrawCore.h"
#include "MathUtils.h"

void DrawOverlay(const std::wstring& title, const std::wstring& hint, COLORREF titleCol)
{
    setfillcolor(RGB(4, 6, 12));
    for (int i = 0; i < 3; ++i)
    {
        solidrectangle(0, 0, VIEW_W, WINDOW_H);
    }
    int bw = std::min(VIEW_W - 160, 620);
    int bh = 200;
    RECT box = MakeRect((VIEW_W - bw) / 2, (WINDOW_H - bh) / 2 - 12, bw, bh);
    setfillcolor(RGB(10, 14, 24));
    solidrectangle(box.left, box.top, box.right, box.bottom);
    setlinecolor(RGB(60, 85, 130));
    rectangle(box.left, box.top, box.right, box.bottom);
    setlinecolor(RGB(90, 165, 255));
    line(box.left + 1, box.top, box.right - 1, box.top);
    DrawCentered(MakeRect(box.left, box.top + 30, bw, 60), 44, titleCol, title);
    DrawCentered(MakeRect(box.left + 12, box.top + 110, bw - 24, 50), 22, RGB(145, 165, 195), hint);
}

RECT DrawResultScreen(const std::wstring& title, COLORREF titleCol, const std::vector<std::pair<std::wstring, std::wstring>>& stats, const std::wstring& hint, bool reserveButtons)
{
    setfillcolor(RGB(4, 6, 12));
    for (int i = 0; i < 3; ++i)
    {
        solidrectangle(0, 0, VIEW_W, WINDOW_H);
    }
    int btnExtra = reserveButtons ? 70 : 0;
    int bw = 520;
    int bh = 80 + static_cast<int>(stats.size()) * 38 + 60 + btnExtra;
    bh = std::min(bh, WINDOW_H - 60);
    RECT box = MakeRect((VIEW_W - bw) / 2, (WINDOW_H - bh) / 2, bw, bh);
    setfillcolor(RGB(10, 14, 24));
    solidrectangle(box.left, box.top, box.right, box.bottom);
    setlinecolor(RGB(55, 80, 125));
    rectangle(box.left, box.top, box.right, box.bottom);
    setlinecolor(titleCol);
    line(box.left + 1, box.top, box.right - 1, box.top);
    DrawCenteredX((box.left + box.right) / 2, box.top + 18, 42, titleCol, title);
    int divY = box.top + 70;
    setlinecolor(RGB(40, 58, 90));
    line(box.left + 20, divY, box.right - 20, divY);
    int y = divY + 14;
    int lx = box.left + 40;
    int rx = box.right - 40;
    for (const auto& st : stats)
    {
        DrawStr(lx, y, 22, RGB(170, 185, 210), st.first);
        settextstyle(22, 0, L"Microsoft YaHei");
        int tw = textwidth(st.second.c_str());
        settextcolor(RGB(0, 0, 0));
        outtextxy(rx - tw + 1, y + 1, st.second.c_str());
        settextcolor(RGB(240, 245, 255));
        outtextxy(rx - tw, y, st.second.c_str());
        y += 38;
    }
    if (!hint.empty())
    {
        DrawCenteredX((box.left + box.right) / 2, box.bottom - (reserveButtons ? 70 : 40), 19, RGB(120, 145, 180), hint);
    }
    return box;
}

std::wstring RankIcon(int r)
{
    if (r == 1)
    {
        return L"◆ ";
    }
    if (r == 2)
    {
        return L"◇ ";
    }
    if (r == 3)
    {
        return L"▫ ";
    }
    return std::to_wstring(r) + L". ";
}