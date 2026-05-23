#include "Scenes.h"
#include "App.h"
#include "DrawCore.h"
#include "BgSnake.h"

namespace
{
    class PlayModeScene final : public Scene
    {
        RECT cardSingle;
        RECT cardMulti;
        RECT backRc;

        void drawSoloPreview(int x, int y, int w, int h) const
        {
            setfillcolor(RGB(14, 20, 32));
            solidrectangle(x, y, x + w, y + h);
            setlinecolor(RGB(20, 30, 48));
            for (int gx = 0; gx < w; gx += 24)
            {
                line(x + gx, y, x + gx, y + h);
            }
            for (int gy = 0; gy < h; gy += 24)
            {
                line(x, y + gy, x + w, y + gy);
            }
            int sx = x + w / 3;
            int sy = y + h / 2;
            for (int i = 0; i < 8; ++i)
            {
                setfillcolor(BlendColor(RGB(70, 230, 120), RGB(20, 60, 30), i * 0.08));
                solidcircle(sx - i * 9, sy + (int)(std::sin(i * 0.6) * 6), 6);
            }
            int ax = x + w * 2 / 3;
            int ay = y + h / 3;
            for (int i = 0; i < 5; ++i)
            {
                setfillcolor(BlendColor(RGB(255, 110, 88), RGB(60, 20, 20), i * 0.1));
                solidcircle(ax + i * 8, ay + (int)(std::cos(i * 0.5) * 5), 5);
            }
            setfillcolor(RGB(90, 215, 255));
            solidcircle(x + w / 2 + 20, y + h * 2 / 3, 3);
            solidcircle(x + w / 4, y + h / 4, 3);
            setfillcolor(RGB(255, 188, 60));
            solidcircle(x + w * 3 / 4, y + h * 3 / 4, 5);
        }

        void drawNetPreview(int x, int y, int w, int h) const
        {
            setfillcolor(RGB(14, 20, 32));
            solidrectangle(x, y, x + w, y + h);
            setlinecolor(RGB(20, 30, 48));
            for (int gx = 0; gx < w; gx += 24)
            {
                line(x + gx, y, x + gx, y + h);
            }
            for (int gy = 0; gy < h; gy += 24)
            {
                line(x, y + gy, x + w, y + gy);
            }
            COLORREF cols[] = { RGB(70,230,120),RGB(100,165,255),RGB(255,170,80),RGB(220,100,220) };
            int snakeY[] = { h / 5,h * 2 / 5,h * 3 / 5,h * 4 / 5 };
            for (int s = 0; s < 4; ++s)
            {
                int sx2 = x + 40 + s * 28;
                int sy2 = y + snakeY[s];
                for (int i = 0; i < 5; ++i)
                {
                    setfillcolor(BlendColor(cols[s], RGB(10, 15, 25), i * 0.12));
                    solidcircle(sx2 - i * 8, sy2 + (int)(std::sin(i * 0.7 + s) * 4), 5);
                }
            }
            int wcx = x + w - 35;
            int wcy = y + 25;
            setlinecolor(RGB(100, 200, 255));
            for (int r = 8; r <= 20; r += 6)
            {
                arc(wcx - r, wcy - r, wcx + r, wcy + r, 0.4f, 2.74f);
            }
            setfillcolor(RGB(100, 200, 255));
            solidcircle(wcx, wcy, 3);
        }

    public:
        PlayModeScene()
        {
            int cw = 380;
            int ch = 340;
            int gap = 80;
            int totalW = cw * 2 + gap;
            int sx = (WINDOW_W - totalW) / 2;
            int sy = WINDOW_H / 2 - ch / 2 + 30;
            cardSingle = MakeRect(sx, sy, cw, ch);
            cardMulti = MakeRect(sx + cw + gap, sy, cw, ch);
            backRc = MakeRect(24, WINDOW_H - 64, 110, 42);
        }

        void onEnter(App& app) override
        {
            app.input().setRelativeMode(false);
        }

        void update(App& app, double dt) override
        {
            GetBgSnake().update(dt);
            if (app.input().pressed(VK_ESCAPE))
            {
                app.openMenu();
                return;
            }
            Vec2 mp = app.input().mousePos();
            if (app.input().leftPressed())
            {
                if (PtInRect2(cardSingle, mp))
                {
                    app.openModeSelect(-1);
                    return;
                }
                if (PtInRect2(cardMulti, mp))
                {
                    app.openLobby();
                    return;
                }
                if (PtInRect2(backRc, mp))
                {
                    app.openMenu();
                    return;
                }
            }
        }

        void render(App& app) override
        {
            GetBgSnake().draw();
            DrawCenteredX(WINDOW_W / 2, 80, 48, RGB(235, 242, 255), L"选择游戏模式");
            Vec2 mp = app.input().mousePos();
            auto drawCard = [&](const RECT& rc, bool hov, auto drawFn, const wchar_t* label)
                {
                    setfillcolor(hov ? RGB(22, 32, 55) : RGB(14, 20, 34));
                    solidrectangle(rc.left, rc.top, rc.right, rc.bottom);
                    setlinecolor(hov ? RGB(90, 155, 255) : RGB(35, 50, 78));
                    rectangle(rc.left, rc.top, rc.right, rc.bottom);
                    if (hov)
                    {
                        setlinecolor(RGB(90, 155, 255));
                        line(rc.left + 1, rc.top, rc.right - 1, rc.top);
                    }
                    int imgX = rc.left + 20;
                    int imgY = rc.top + 20;
                    int imgW = rc.right - rc.left - 40;
                    int imgH = rc.bottom - rc.top - 80;
                    drawFn(imgX, imgY, imgW, imgH);
                    DrawCenteredX((rc.left + rc.right) / 2, rc.bottom - 48, 26, RGB(230, 240, 255), label);
                };
            drawCard(cardSingle, PtInRect2(cardSingle, mp), [this](int x, int y, int w, int h)
                     {
                         drawSoloPreview(x, y, w, h);
                     }, L"单机模式");
            drawCard(cardMulti, PtInRect2(cardMulti, mp), [this](int x, int y, int w, int h)
                     {
                         drawNetPreview(x, y, w, h);
                     }, L"联机模式");
            DrawBackBtn(PtInRect2(backRc, mp));
        }
    };
}

std::unique_ptr<Scene> CreatePlayModeScene()
{
    return std::make_unique<PlayModeScene>();
}