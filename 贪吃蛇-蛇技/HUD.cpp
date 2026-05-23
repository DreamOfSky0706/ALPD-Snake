#include "HUD.h"

void HUD_Text(int x, int y, int size, COLORREF c, const std::wstring& t)
{
    settextstyle(size, 0, L"Microsoft YaHei");
    settextcolor(RGB(0, 0, 0));
    outtextxy(x + 1, y + 1, t.c_str());
    settextcolor(c);
    outtextxy(x, y, t.c_str());
}

void HUD_TextRight(int rx, int y, int size, COLORREF c, const std::wstring& t)
{
    settextstyle(size, 0, L"Microsoft YaHei");
    int tw = textwidth(t.c_str());
    settextcolor(RGB(0, 0, 0));
    outtextxy(rx - tw + 1, y + 1, t.c_str());
    settextcolor(c);
    outtextxy(rx - tw, y, t.c_str());
}

void HUD_TextCenter(int cx, int y, int size, COLORREF c, const std::wstring& t)
{
    settextstyle(size, 0, L"Microsoft YaHei");
    int tw = textwidth(t.c_str());
    settextcolor(RGB(0, 0, 0));
    outtextxy(cx - tw / 2 + 1, y + 1, t.c_str());
    settextcolor(c);
    outtextxy(cx - tw / 2, y, t.c_str());
}

void HUD_Box(int x, int y, int w, int h, COLORREF bg, double alpha)
{
    setfillcolor(BlendColor(bg, RGB(12, 15, 24), 1.0 - alpha));
    solidrectangle(x, y, x + w, y + h);
}

void HUD_Leaderboard(int rx, int ty, const std::vector<std::tuple<int, std::wstring, int, COLORREF>>& entries)
{
    if (entries.empty())
    {
        return;
    }
    int y = ty;
    for (const auto& e : entries)
    {
        int rank = std::get<0>(e);
        const std::wstring& name = std::get<1>(e);
        int score = std::get<2>(e);
        COLORREF col = std::get<3>(e);
        std::wstring rankStr = std::to_wstring(rank) + L".";
        std::wstring scoreStr = std::to_wstring(score);
        settextstyle(19, 0, L"Microsoft YaHei");
        int scoreW = textwidth(scoreStr.c_str());
        int nameW = textwidth(name.c_str());
        int rankW = textwidth(rankStr.c_str());
        int scoreX = rx - scoreW;
        int nameX = scoreX - 12 - nameW;
        int rankX = nameX - 4 - rankW;
        settextcolor(RGB(0, 0, 0));
        outtextxy(rankX + 1, y + 1, rankStr.c_str());
        outtextxy(nameX + 1, y + 1, name.c_str());
        outtextxy(scoreX + 1, y + 1, scoreStr.c_str());
        settextcolor(RGB(140, 155, 180));
        outtextxy(rankX, y, rankStr.c_str());
        settextcolor(col);
        outtextxy(nameX, y, name.c_str());
        settextcolor(RGB(210, 220, 240));
        outtextxy(scoreX, y, scoreStr.c_str());
        y += 24;
    }
}