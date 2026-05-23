#pragma once
#include "Common.h"

class Countdown
{
    double timer_{ 3.0 };
    bool active_{ true };
    bool done_{ false };
public:
    void update(double dt)
    {
        if (!active_ || done_)
        {
            return;
        }
        timer_ -= dt;
        if (timer_ <= 0)
        {
            done_ = true;
            active_ = false;
            timer_ = 0;
        }
    }

    bool isActive() const
    {
        return active_ && !done_;
    }

    bool isDone() const
    {
        return done_;
    }

    int displayNumber() const
    {
        return (int)std::ceil(timer_);
    }

    void draw() const
    {
        if (!active_ || done_)
        {
            return;
        }
        int num = clampv(displayNumber(), 1, 3);
        wchar_t buf[4];
        swprintf_s(buf, L"%d", num);
        COLORREF col;
        if (num == 3)
        {
            col = RGB(255, 100, 100);
        }
        else if (num == 2)
        {
            col = RGB(255, 210, 80);
        }
        else
        {
            col = RGB(100, 255, 130);
        }
        int cx = WINDOW_W / 2;
        int cy = WINDOW_H / 2;
        setlinecolor(col);
        circle(cx, cy, 90);
        circle(cx, cy, 94);
        settextstyle(110, 0, L"Consolas");
        settextcolor(col);
        int tw = textwidth(buf);
        int th = textheight(buf);
        outtextxy(cx - tw / 2, cy - th / 2 - 4, buf);
        settextstyle(18, 0, _T("微软雅黑"));
        settextcolor(RGB(180, 195, 220));
        const wchar_t* hint = L"准备开始";
        int hw = textwidth(hint);
        outtextxy(cx - hw / 2, cy + 52, hint);
    }
};