#include "Scenes.h"
#include "App.h"
#include "DrawCore.h"
#include "BgSnake.h"

namespace
{
    class MenuScene final : public Scene
    {
        RECT btnPlay;
        RECT btnSkin;
        RECT btnRec;
        RECT btnQuit;
    public:
        MenuScene()
        {
            GetBgSnake().ensureInit();
            int bw = 260;
            int bh = 54;
            int cx = WINDOW_W / 2;
            int y0 = WINDOW_H / 2 + 40;
            int gap = 72;
            btnPlay = MakeRect(cx - bw / 2, y0, bw, bh);
            btnSkin = MakeRect(cx - bw / 2, y0 + gap, bw, bh);
            btnRec = MakeRect(cx - bw / 2, y0 + gap * 2, bw, bh);
            btnQuit = MakeRect(cx - bw / 2, y0 + gap * 3, bw, bh);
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
                app.quit();
                return;
            }
            Vec2 mp = app.input().mousePos();
            if (app.input().leftPressed())
            {
                if (PtInRect2(btnPlay, mp))
                {
                    app.openPlayMode();
                    return;
                }
                if (PtInRect2(btnSkin, mp))
                {
                    app.openSkinSelect();
                    return;
                }
                if (PtInRect2(btnRec, mp))
                {
                    app.openRecords();
                    return;
                }
                if (PtInRect2(btnQuit, mp))
                {
                    app.quit();
                    return;
                }
            }
        }

        void render(App& app) override
        {
            GetBgSnake().draw();
            DrawCenteredX(WINDOW_W / 2, WINDOW_H / 2 - 160, 88, RGB(240, 245, 255), L"蛇技");
            Vec2 mp = app.input().mousePos();
            DrawBtn(btnPlay, L"开始游戏", PtInRect2(btnPlay, mp), RGB(72, 195, 130), 26);
            DrawBtn(btnSkin, L"更换皮肤", PtInRect2(btnSkin, mp), RGB(155, 138, 198), 26);
            DrawBtn(btnRec, L"个人纪录", PtInRect2(btnRec, mp), RGB(100, 165, 240), 26);
            DrawBtn(btnQuit, L"退出游戏", PtInRect2(btnQuit, mp), RGB(140, 70, 80), 26);
        }
    };
}

std::unique_ptr<Scene> CreateMenuScene()
{
    return std::make_unique<MenuScene>();
}