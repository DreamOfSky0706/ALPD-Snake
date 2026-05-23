#include "Scenes.h"
#include "App.h"
#include "DrawCore.h"
#include "SnakeDraw.h"

namespace
{
    class SkinSelectScene final : public Scene
    {
        double waveTime{};
        RECT backRc;
        int hovPat{ -1 };
        int hovPri{ -1 };
        int hovSec{ -1 };

        static constexpr int PAT_COUNT = 5;
        static constexpr int PAT_Y = 108;
        static constexpr int PRI_Y = 230;
        static constexpr int SEC_Y = 340;
        static constexpr int PREVIEW_Y = 620;

        RECT patRect(int i) const
        {
            int w = 180;
            int h = 50;
            int gap = 16;
            int total = PAT_COUNT * (w + gap) - gap;
            int sx = (WINDOW_W - total) / 2;
            return MakeRect(sx + i * (w + gap), PAT_Y, w, h);
        }

        RECT colorRect(int row, int i) const
        {
            int r = 22;
            int gap = 14;
            int total = PaletteSize() * (r * 2 + gap) - gap;
            int sx = (WINDOW_W - total) / 2;
            int y = (row == 0) ? PRI_Y : SEC_Y;
            return MakeRect(sx + i * (r * 2 + gap), y, r * 2, r * 2);
        }

    public:
        SkinSelectScene()
        {
            backRc = MakeRect(24, WINDOW_H - 64, 110, 42);
        }

        void onEnter(App& app)override
        {
            app.input().setRelativeMode(false);
        }

        void update(App& app, double dt)override
        {
            waveTime += dt;
            if (app.input().pressed(VK_ESCAPE))
            {
                app.openMenu();
                return;
            }
            Vec2 mp = app.input().mousePos();
            hovPat = -1;
            hovPri = -1;
            hovSec = -1;
            for (int i = 0; i < PAT_COUNT; ++i)
            {
                if (PtInRect2(patRect(i), mp))
                {
                    hovPat = i;
                    if (app.input().leftPressed())
                    {
                        app.save().skinPattern = i;
                        app.save().save();
                    }
                }
            }
            for (int i = 0; i < PaletteSize(); ++i)
            {
                if (PtInRect2(colorRect(0, i), mp))
                {
                    hovPri = i;
                    if (app.input().leftPressed())
                    {
                        app.save().skinPrimary = i;
                        app.save().save();
                    }
                }
                if (PtInRect2(colorRect(1, i), mp))
                {
                    hovSec = i;
                    if (app.input().leftPressed())
                    {
                        app.save().skinSecondary = i;
                        app.save().save();
                    }
                }
            }
            if (app.input().leftPressed() && PtInRect2(backRc, mp))
            {
                app.openMenu();
                return;
            }
        }

        void render(App& app)override
        {
            DrawPageBg();
            Vec2 mp = app.input().mousePos();
            int selPat = app.save().skinPattern;
            int selPri = app.save().skinPrimary;
            int selSec = app.save().skinSecondary;
            SkinDef curSkin = BuildSkin(selPat, selPri, selSec);
            DrawCenteredX(WINDOW_W / 2, 20, 42, RGB(232, 238, 252), L"自定义皮肤");
            DrawCenteredX(WINDOW_W / 2, PAT_Y - 30, 22, RGB(140, 165, 200), L"选择样式");
            for (int i = 0; i < PAT_COUNT; ++i)
            {
                RECT rc = patRect(i);
                bool sel = (i == selPat);
                bool hov = (i == hovPat);
                COLORREF fill = sel ? RGB(28, 42, 72) : (hov ? RGB(22, 32, 55) : RGB(14, 18, 30));
                COLORREF border = sel ? RGB(90, 155, 255) : (hov ? RGB(62, 92, 148) : RGB(35, 48, 75));
                setfillcolor(fill);
                solidrectangle(rc.left, rc.top, rc.right, rc.bottom);
                setlinecolor(border);
                rectangle(rc.left, rc.top, rc.right, rc.bottom);
                if (sel)
                {
                    setlinecolor(RGB(110, 170, 255));
                    line(rc.left + 1, rc.top, rc.right - 1, rc.top);
                }
                int px0 = rc.left + 8;
                SkinDef demo = { curSkin.primary,curSkin.secondary,static_cast<SkinPattern>(i) };
                for (int k = 0; k < 8; ++k)
                {
                    setfillcolor(SkinColor(demo, k, 8));
                    solidcircle(px0 + k * 8 + 4, rc.top + 25, 5);
                }
                DrawStr(px0 + 75, rc.top + 12, 20, sel ? RGB(110, 170, 255) : RGB(180, 195, 220), PatternName(static_cast<SkinPattern>(i)));
                if (sel)
                {
                    DrawStr(rc.right - 45, rc.top + 14, 17, RGB(110, 252, 168), L"✓");
                }
            }
            DrawCenteredX(WINDOW_W / 2, PRI_Y - 30, 22, RGB(140, 165, 200), L"选择主色");
            auto& pal = ColorPalette();
            for (int i = 0; i < PaletteSize(); ++i)
            {
                RECT rc = colorRect(0, i);
                int cx = (rc.left + rc.right) / 2;
                int cy = (rc.top + rc.bottom) / 2;
                int r = 20;
                bool sel = (i == selPri);
                bool hov = (i == hovPri);
                setfillcolor(pal[i]);
                solidcircle(cx, cy, r);
                if (sel)
                {
                    setlinecolor(RGB(255, 255, 255));
                    circle(cx, cy, r + 3);
                    circle(cx, cy, r + 4);
                }
                else if (hov)
                {
                    setlinecolor(RGB(150, 180, 220));
                    circle(cx, cy, r + 2);
                }
                else
                {
                    setlinecolor(BlendColor(pal[i], RGB(0, 0, 0), 0.4));
                    circle(cx, cy, r + 1);
                }
            }
            DrawCenteredX(WINDOW_W / 2, SEC_Y - 30, 22, RGB(140, 165, 200), L"选择副色");
            for (int i = 0; i < PaletteSize(); ++i)
            {
                RECT rc = colorRect(1, i);
                int cx = (rc.left + rc.right) / 2;
                int cy = (rc.top + rc.bottom) / 2;
                int r = 20;
                bool sel = (i == selSec);
                bool hov = (i == hovSec);
                setfillcolor(pal[i]);
                solidcircle(cx, cy, r);
                if (sel)
                {
                    setlinecolor(RGB(255, 255, 255));
                    circle(cx, cy, r + 3);
                    circle(cx, cy, r + 4);
                }
                else if (hov)
                {
                    setlinecolor(RGB(150, 180, 220));
                    circle(cx, cy, r + 2);
                }
                else
                {
                    setlinecolor(BlendColor(pal[i], RGB(0, 0, 0), 0.4));
                    circle(cx, cy, r + 1);
                }
            }
            DrawDivider(120, WINDOW_W - 120, PREVIEW_Y - 28, RGB(35, 50, 80));
            DrawCenteredX(WINDOW_W / 2, PREVIEW_Y - 24, 20, RGB(140, 160, 195), L"预览");
            double screenY = PREVIEW_Y + 60;
            std::vector<Vec2> previewBody(50);
            double radius = 14;
            for (int k = 0; k < 50; ++k)
            {
                previewBody[k] = Vec2(WINDOW_W / 2.0 - 340 + k * 14.0, screenY + std::cos(waveTime * 2.5 + k * 0.32) * 16.0);
            }
            Vec2 fakeDir = (previewBody[0] - previewBody[1]).normalized();
            Vec2 fakeCam(WINDOW_W / 2.0, WINDOW_H / 2.0);
            DrawSnake2D(previewBody, radius, curSkin, fakeDir, true, false, fakeCam, false);
            DrawBackBtn(PtInRect2(backRc, mp));
        }
    };
}

std::unique_ptr<Scene> CreateSkinSelectScene()
{
    return std::make_unique<SkinSelectScene>();
}