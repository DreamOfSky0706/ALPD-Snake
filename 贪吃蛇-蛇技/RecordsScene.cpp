#include "Scenes.h"
#include "App.h"
#include "DrawCore.h"
#include "HUD.h"

namespace
{
    class RecordsScene final : public Scene
    {
        RECT backRc;
        int tab_{};

    public:
        RecordsScene()
        {
            backRc = MakeRect(24, WINDOW_H - 64, 110, 42);
        }

        void onEnter(App& app) override
        {
            app.input().setRelativeMode(false);
        }

        void update(App& app, double) override
        {
            if (app.input().pressed(VK_ESCAPE))
            {
                app.openMenu();
                return;
            }
            Vec2 mp = app.input().mousePos();
            if (app.input().leftPressed())
            {
                if (PtInRect2(backRc, mp))
                {
                    app.openMenu();
                    return;
                }
                for (int i = 0; i < 4; ++i)
                {
                    RECT tr = MakeRect(80 + i * 160, 90, 148, 42);
                    if (PtInRect2(tr, mp))
                    {
                        tab_ = i;
                        break;
                    }
                }
            }
        }

        void render(App& app) override
        {
            DrawPageBg();
            DrawCenteredX(WINDOW_W / 2, 24, 46, RGB(232, 238, 252), L"个人纪录");
            Vec2 mp = app.input().mousePos();
            const wchar_t* tabNames[] = { L"总览", L"经典", L"2D对战", L"3D对战" };
            for (int i = 0; i < 4; ++i)
            {
                RECT tr = MakeRect(80 + i * 160, 90, 148, 42);
                bool sel = (i == tab_);
                bool hov = PtInRect2(tr, mp);
                setfillcolor(sel ? RGB(28, 42, 68) : (hov ? RGB(20, 30, 50) : RGB(14, 20, 34)));
                solidrectangle(tr.left, tr.top, tr.right, tr.bottom);
                setlinecolor(sel ? RGB(90, 165, 255) : RGB(40, 58, 90));
                rectangle(tr.left, tr.top, tr.right, tr.bottom);
                if (sel)
                {
                    setlinecolor(RGB(90, 165, 255));
                    line(tr.left + 1, tr.top, tr.right - 1, tr.top);
                }
                DrawCenteredX((tr.left + tr.right) / 2, tr.top + 9, 22, sel ? RGB(235, 245, 255) : RGB(140, 165, 200), tabNames[i]);
            }
            const auto& sv = app.save();
            int y = 155;
            int lx = 60;
            wchar_t buf[128];
            if (tab_ == 0)
            {
                DrawCenteredX(WINDOW_W / 2, y, 30, RGB(210, 220, 240), L"—— 游戏总览 ——");
                y += 50;
                swprintf_s(buf, L"总游戏次数: %d", sv.totalGames);
                HUD_Text(lx, y, 26, RGB(170, 190, 220), buf);
                y += 40;
                swprintf_s(buf, L"总胜场: %d", sv.totalWins);
                HUD_Text(lx, y, 26, RGB(170, 190, 220), buf);
                y += 40;
                swprintf_s(buf, L"总击杀: %d", sv.totalKills);
                HUD_Text(lx, y, 26, RGB(170, 190, 220), buf);
                y += 40;
                setlinecolor(RGB(35, 52, 80));
                line(lx, y, WINDOW_W - 60, y);
                y += 22;
                int cw = 0;
                for (int d = 0; d < 3; ++d)
                {
                    cw += sv.classicWins[d];
                }
                swprintf_s(buf, L"经典模式胜场: %d", cw);
                HUD_Text(lx, y, 24, RGB(150, 175, 210), buf);
                y += 36;
                int cb = 0;
                for (int d = 0; d < 3; ++d)
                {
                    if (sv.classicHigh[d] > cb)
                    {
                        cb = sv.classicHigh[d];
                    }
                }
                swprintf_s(buf, L"经典模式最高分: %d", cb);
                HUD_Text(lx, y, 24, RGB(150, 175, 210), buf);
                y += 36;
                setlinecolor(RGB(35, 52, 80));
                line(lx, y, WINDOW_W - 60, y);
                y += 22;
                swprintf_s(buf, L"2D对战胜场: %d    最高击杀: %d", sv.wins2D, sv.bestKills2D);
                HUD_Text(lx, y, 24, RGB(150, 175, 210), buf);
                y += 36;
                swprintf_s(buf, L"3D对战胜场: %d    最高击杀: %d", sv.wins3D, sv.bestKills3D);
                HUD_Text(lx, y, 24, RGB(150, 175, 210), buf);
                y += 36;
            }
            else if (tab_ == 1)
            {
                const wchar_t* dnames[] = { L"简单", L"普通", L"困难" };
                DrawCenteredX(WINDOW_W / 2, y, 30, RGB(210, 220, 240), L"—— 经典模式纪录 ——");
                y += 50;
                for (int d = 0; d < 3; ++d)
                {
                    swprintf_s(buf, L"◆ %s", dnames[d]);
                    HUD_Text(lx, y, 26, RGB(200, 215, 240), buf);
                    y += 38;
                    swprintf_s(buf, L"   胜场: %d", sv.classicWins[d]);
                    HUD_Text(lx, y, 24, RGB(160, 180, 210), buf);
                    y += 34;
                    swprintf_s(buf, L"   最高分: %d", sv.classicHigh[d]);
                    HUD_Text(lx, y, 24, RGB(160, 180, 210), buf);
                    y += 34;
                    swprintf_s(buf, L"   游戏次数: %d", sv.classicPlays[d]);
                    HUD_Text(lx, y, 24, RGB(160, 180, 210), buf);
                    y += 34;
                    if (d < 2)
                    {
                        setlinecolor(RGB(35, 52, 80));
                        line(lx, y, WINDOW_W - 60, y);
                        y += 18;
                    }
                }
            }
            else if (tab_ == 2)
            {
                DrawCenteredX(WINDOW_W / 2, y, 30, RGB(210, 220, 240), L"—— 2D 对战纪录 ——");
                y += 50;
                swprintf_s(buf, L"总游戏次数: %d", sv.plays2D);
                HUD_Text(lx, y, 26, RGB(170, 190, 220), buf);
                y += 40;
                swprintf_s(buf, L"总胜场: %d", sv.wins2D);
                HUD_Text(lx, y, 26, RGB(170, 190, 220), buf);
                y += 40;
                swprintf_s(buf, L"最高单场击杀: %d", sv.bestKills2D);
                HUD_Text(lx, y, 26, RGB(170, 190, 220), buf);
                y += 40;
            }
            else
            {
                DrawCenteredX(WINDOW_W / 2, y, 30, RGB(210, 220, 240), L"—— 3D 对战纪录 ——");
                y += 50;
                swprintf_s(buf, L"总游戏次数: %d", sv.plays3D);
                HUD_Text(lx, y, 26, RGB(170, 190, 220), buf);
                y += 40;
                swprintf_s(buf, L"总胜场: %d", sv.wins3D);
                HUD_Text(lx, y, 26, RGB(170, 190, 220), buf);
                y += 40;
                swprintf_s(buf, L"最高单场击杀: %d", sv.bestKills3D);
                HUD_Text(lx, y, 26, RGB(170, 190, 220), buf);
                y += 40;
            }
            DrawBackBtn(PtInRect2(backRc, mp));
        }
    };
}

std::unique_ptr<Scene> CreateRecordsScene()
{
    return std::make_unique<RecordsScene>();
}