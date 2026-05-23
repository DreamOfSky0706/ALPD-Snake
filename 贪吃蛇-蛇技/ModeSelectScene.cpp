#include "Scenes.h"
#include "App.h"
#include "DrawCore.h"
#include "DemoArt.h"
#include "GameTypes.h"

namespace
{
    struct Card
    {
        RECT rc;
        std::wstring title;
        std::vector<std::wstring> desc;
        COLORREF accent;
        int action;
    };

    class ModeSelectScene final : public Scene
    {
        int group;
        RECT backRc;
        std::vector<Card> cards;

        void buildCards()
        {
            cards.clear();
            int cx = WINDOW_W / 2;
            if (group == -1)
            {
                int cw = 360;
                int ch = 380;
                int gap = 50;
                int sx = cx - (cw * 3 + gap * 2) / 2;
                int ty = 130;
                cards.push_back({ MakeRect(sx,ty,cw,ch),L"经典模式",{L"方向键控制，吃食物增长",L"达到目标分获胜"},RGB(72,195,130),0 });
                cards.push_back({ MakeRect(sx + cw + gap,ty,cw,ch),L"2D 对战",{L"鼠标转向，左键冲刺",L"活到最后"},RGB(90,165,255),1 });
                cards.push_back({ MakeRect(sx + cw * 2 + gap * 2,ty,cw,ch),L"3D 对战",{L"WASD移动，V键切换视角",L"限时3分钟，总分最高者获胜"},RGB(155,120,250),2 });
            }
            else if (group == 0)
            {
                int cw = 320;
                int ch = 340;
                int gap = 50;
                int sx = cx - (cw * 3 + gap * 2) / 2;
                int ty = 120;
                cards.push_back({ MakeRect(sx,ty,cw,ch),L"简单",{L"目标45分",L"3条命",L"蛇死亡后变成食物"},RGB(68,192,115),0 });
                cards.push_back({ MakeRect(sx + cw + gap,ty,cw,ch),L"普通",{L"目标35分",L"3条命",L"蛇死亡后变成墙壁"},RGB(70,152,225),1 });
                cards.push_back({ MakeRect(sx + cw * 2 + gap * 2,ty,cw,ch),L"困难",{L"目标40分",L"一命通关"},RGB(208,85,85),2 });
            }
            else if (group == 1)
            {
                int cw = 220;
                int ch = 300;
                int gap = 20;
                int sx = cx - (cw * 3 + gap * 2) / 2;
                int ty = 100;
                struct M2
                {
                    Mode2D m;
                    std::vector<std::wstring> d;
                    COLORREF c;
                };
                M2 ms[] = {
                    {Mode2D::Standard,{L"无特殊规则",L"活到最后"},RGB(68,165,235)},
                    {Mode2D::Storm,{L"安全圈会逐步缩小",L"在圈外会持续扣分",L"活到最后"},RGB(212,102,82)},
                    {Mode2D::Beacon,{L"处于据点范围内持续得分",L"限时3分钟",L"结束时总分最高者获胜"},RGB(192,152,52)},
                    {Mode2D::Portal,{L"场上存在多对传送门",L"善用传送门作战",L"活到最后"},RGB(148,115,248)},
                    {Mode2D::Fog,{L"分数越高，视野越小",L"安全圈会逐步缩小",L"活到最后"},RGB(108,138,178)},
                    {Mode2D::Gravity,{L"引力范围内有大量食物",L"触碰中心立即死亡",L"活到最后"},RGB(178,108,218)},
                };
                for (int i = 0; i < 6; ++i)
                {
                    int col = i % 3;
                    int row = i / 3;
                    cards.push_back({ MakeRect(sx + col * (cw + gap),ty + row * (ch + 30),cw,ch),ModeName2D(ms[i].m),ms[i].d,ms[i].c,i });
                }
            }
            else
            {
                int cw = 340;
                int ch = 360;
                int gap = 50;
                int sx = cx - (cw * 3 + gap * 2) / 2;
                int ty = 120;
                struct M3
                {
                    Mode3D m;
                    std::vector<std::wstring> d;
                    COLORREF c;
                };
                M3 ms[] = {
                    {Mode3D::Standard,{L"无特殊规则",L"限时3分钟，总分最高者获胜"},RGB(105,115,250)},
                    {Mode3D::Rings,{L"穿过环门可得分并加速",L"限时3分钟，总分最高者获胜"},RGB(112,208,155)},
                    {Mode3D::Portal,{L"场上有多对传送门",L"限时3分钟，总分最高者获胜"},RGB(170,115,250)},
                };
                for (int i = 0; i < 3; ++i)
                {
                    cards.push_back({ MakeRect(sx + i * (cw + gap),ty,cw,ch),ModeName3D(ms[i].m),ms[i].d,ms[i].c,i });
                }
            }
        }

    public:
        ModeSelectScene(int g) :group(g)
        {
            backRc = MakeRect(24, WINDOW_H - 64, 110, 42);
            buildCards();
        }

        void onEnter(App& app) override
        {
            app.input().setRelativeMode(false);
        }

        void update(App& app, double) override
        {
            if (app.input().pressed(VK_ESCAPE))
            {
                if (group == -1)
                {
                    app.openMenu();
                }
                else
                {
                    app.openModeSelect(-1);
                }
                return;
            }
            Vec2 mp = app.input().mousePos();
            if (app.input().leftPressed())
            {
                if (PtInRect2(backRc, mp))
                {
                    if (group == -1)
                    {
                        app.openMenu();
                    }
                    else
                    {
                        app.openModeSelect(-1);
                    }
                    return;
                }
                for (const auto& c : cards)
                {
                    if (PtInRect2(c.rc, mp))
                    {
                        if (group == -1)
                        {
                            app.openModeSelect(c.action);
                        }
                        else if (group == 0)
                        {
                            app.openClassic(c.action);
                        }
                        else if (group == 1)
                        {
                            app.openBattle2D(static_cast<Mode2D>(c.action));
                        }
                        else
                        {
                            app.openBattle3D(static_cast<Mode3D>(c.action));
                        }
                        return;
                    }
                }
            }
        }

        void render(App& app) override
        {
            DrawPageBg();
            setlinecolor(RGB(14, 20, 32));
            for (int x = 0; x <= WINDOW_W; x += 60)
            {
                line(x, 0, x, WINDOW_H);
            }
            for (int y = 0; y <= WINDOW_H; y += 60)
            {
                line(0, y, WINDOW_W, y);
            }
            const wchar_t* titles[] = { L"选择游戏模式",L"经典模式",L"2D 对战",L"3D 对战" };
            DrawCenteredX(WINDOW_W / 2, 30, 42, RGB(235, 242, 255), titles[group + 1]);
            Vec2 mp = app.input().mousePos();
            for (const auto& c : cards)
            {
                bool hov = PtInRect2(c.rc, mp);
                setfillcolor(hov ? BlendColor(c.accent, RGB(0, 0, 0), 0.60) : BlendColor(c.accent, RGB(0, 0, 0), 0.78));
                solidrectangle(c.rc.left, c.rc.top, c.rc.right, c.rc.bottom);
                setlinecolor(hov ? BlendColor(c.accent, RGB(255, 255, 255), 0.40) : BlendColor(c.accent, RGB(255, 255, 255), 0.12));
                rectangle(c.rc.left, c.rc.top, c.rc.right, c.rc.bottom);
                if (hov)
                {
                    setlinecolor(c.accent);
                    line(c.rc.left + 1, c.rc.top, c.rc.right - 1, c.rc.top);
                }
                int cw = c.rc.right - c.rc.left;
                DrawCenteredX((c.rc.left + c.rc.right) / 2, c.rc.top + 10, 28, RGB(240, 245, 255), c.title);
                int imgH = (group == -1) ? 180 : 120;
                int imgY = c.rc.top + 50;
                int imgW = cw - 20;
                int imgX = c.rc.left + 10;
                if (group == -1)
                {
                    if (c.action == 0)
                    {
                        DemoArt::drawClassic(imgX, imgY, imgW, imgH);
                    }
                    else if (c.action == 1)
                    {
                        DemoArt::draw2D(imgX, imgY, imgW, imgH);
                    }
                    else
                    {
                        DemoArt::draw3D(imgX, imgY, imgW, imgH);
                    }
                }
                else
                {
                    DemoArt::drawSub(imgX, imgY, imgW, imgH, group, c.action);
                    if (group == 2)
                    {
                        int icx = imgX + imgW / 2;
                        int icy = imgY + imgH / 2;
                        if (c.action == 1)
                        {
                            setlinecolor(RGB(255, 210, 80));
                            ellipse(icx - 28, icy - 12, icx + 28, icy + 12);
                            ellipse(icx - 24, icy - 9, icx + 24, icy + 9);
                        }
                        if (c.action == 2)
                        {
                            setlinecolor(RGB(120, 80, 255));
                            circle(icx - 40, icy, 20);
                            circle(icx - 40, icy, 26);
                            setlinecolor(RGB(255, 120, 80));
                            circle(icx + 40, icy, 20);
                            circle(icx + 40, icy, 26);
                            setlinecolor(RGB(100, 100, 160));
                            line(icx - 14, icy, icx + 14, icy);
                        }
                    }
                }
                int descY = imgY + imgH + 10;
                int descH = c.rc.bottom - descY - 8;
                if (descH > 20)
                {
                    RECT db = MakeRect(c.rc.left + 6, descY, cw - 12, descH);
                    setfillcolor(RGB(10, 14, 24));
                    solidrectangle(db.left, db.top, db.right, db.bottom);
                    setlinecolor(RGB(32, 48, 78));
                    rectangle(db.left, db.top, db.right, db.bottom);
                    int dy = db.top + 8;
                    for (const auto& ln : c.desc)
                    {
                        if (dy >= db.bottom - 20)
                        {
                            break;
                        }
                        DrawCenteredX((db.left + db.right) / 2, dy, 18, RGB(185, 200, 225), ln);
                        dy += 25;
                    }
                }
            }
            DrawBackBtn(PtInRect2(backRc, mp));
        }
    };
}

std::unique_ptr<Scene> CreateModeSelectScene(int g)
{
    return std::make_unique<ModeSelectScene>(g);
}