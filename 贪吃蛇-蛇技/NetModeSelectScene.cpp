#include "Scenes.h"
#include "App.h"
#include "DrawCore.h"
#include "DemoArt.h"
#include "GameTypes.h"
#include "NetClient.h"
#include "NetCommon.h"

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

    class NetModeSelectScene final : public Scene
    {
        bool isHost_;
        int group_{ -1 };
        RECT backRc;
        std::vector<Card> cards;

        void buildCards()
        {
            cards.clear();
            int cx = WINDOW_W / 2;
            if (group_ == -1)
            {
                int cw = 420;
                int ch = 400;
                int gap = 60;
                int sx = cx - (cw * 2 + gap) / 2;
                int ty = 130;
                cards.push_back({ MakeRect(sx,ty,cw,ch),L"经典模式",{L"方向键控制，吃食物增长",L"达到目标分获胜"},RGB(72,195,130),0 });
                cards.push_back({ MakeRect(sx + cw + gap,ty,cw,ch),L"2D 对战",{L"鼠标转向，左键冲刺",L"活到最后"},RGB(90,165,255),1 });
            }
            else if (group_ == 0)
            {
                int cw = 320;
                int ch = 340;
                int gap = 50;
                int sx = cx - (cw * 3 + gap * 2) / 2;
                int ty = 120;
                cards.push_back({ MakeRect(sx,ty,cw,ch),L"简单",{L"目标45分",L"5条命",L"蛇死亡后变成食物"},RGB(68,192,115),0 });
                cards.push_back({ MakeRect(sx + cw + gap,ty,cw,ch),L"普通",{L"目标35分",L"5条命",L"蛇死亡后变成墙壁"},RGB(70,152,225),1 });
                cards.push_back({ MakeRect(sx + cw * 2 + gap * 2,ty,cw,ch),L"困难",{L"目标40分",L"一命通关"},RGB(208,85,85),2 });
            }
            else if (group_ == 1)
            {
                int cw = 260;
                int ch = 310;
                int gap = 30;
                int totalW = cw * 2 + gap;
                int sx = cx - totalW / 2;
                int ty = 110;
                struct M2
                {
                    Mode2D m;
                    std::vector<std::wstring> d;
                    COLORREF c;
                };
                M2 ms[] = {
                    {Mode2D::Standard,{L"无特殊规则",L"活到最后"},RGB(68,165,235)},
                    {Mode2D::Beacon,  {L"处于据点范围内持续得分",L"限时3分钟",L"结束时总分最高者获胜"},RGB(192,152,52)},
                    {Mode2D::Portal,  {L"场上存在多对传送门",L"善用传送门作战",L"活到最后"},RGB(148,115,248)},
                    {Mode2D::Gravity, {L"引力范围内有大量食物",L"触碰中心立即死亡",L"活到最后"},RGB(178,108,218)},
                };
                for (int i = 0; i < 4; ++i)
                {
                    int col = i % 2;
                    int row = i / 2;
                    cards.push_back({ MakeRect(sx + col * (cw + gap), ty + row * (ch + 30), cw, ch),ModeName2D(ms[i].m), ms[i].d, ms[i].c, (int)ms[i].m });
                }
            }
        }

        void sendModeSelection(int dim, int modeIdx, int diffOrExtra)
        {
            if (!isHost_)
            {
                return;
            }
            NetModeSelection sel{};
            sel.type = NET_MODE_SEL;
            sel.dim = (uint8_t)dim;
            sel.modeIdx = (uint8_t)modeIdx;
            sel.diffOrExtra = (uint8_t)diffOrExtra;
            NetClient::Get().sendBinary((const char*)&sel, sizeof(sel));
        }

    public:
        NetModeSelectScene(bool h) :isHost_(h)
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
                if (group_ == -1)
                {
                    app.openRoom(isHost_);
                }
                else
                {
                    group_ = -1;
                    buildCards();
                }
                return;
            }
            Vec2 mp = app.input().mousePos();
            if (app.input().leftPressed())
            {
                if (PtInRect2(backRc, mp))
                {
                    if (group_ == -1)
                    {
                        app.openRoom(isHost_);
                    }
                    else
                    {
                        group_ = -1;
                        buildCards();
                    }
                    return;
                }
                for (const auto& c : cards)
                {
                    if (PtInRect2(c.rc, mp))
                    {
                        if (group_ == -1)
                        {
                            group_ = c.action;
                            buildCards();
                        }
                        else if (group_ == 0)
                        {
                            sendModeSelection(0, 0, c.action);
                            app.openNetClassic(c.action, isHost_);
                        }
                        else if (group_ == 1)
                        {
                            sendModeSelection(1, c.action, 0);
                            app.openNetBattle2D(static_cast<Mode2D>(c.action), isHost_);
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
            const wchar_t* titles[] = { L"选择联机模式",L"经典模式",L"2D 对战" };
            DrawCenteredX(WINDOW_W / 2, 30, 42, RGB(235, 242, 255), titles[group_ + 1]);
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
                int cw2 = c.rc.right - c.rc.left;
                DrawCenteredX((c.rc.left + c.rc.right) / 2, c.rc.top + 10, 28, RGB(240, 245, 255), c.title);
                int imgH = (group_ == -1) ? 180 : 120;
                int imgY = c.rc.top + 50;
                int imgW = cw2 - 20;
                int imgX = c.rc.left + 10;
                if (group_ == -1)
                {
                    if (c.action == 0)
                    {
                        DemoArt::drawClassic(imgX, imgY, imgW, imgH);
                    }
                    else
                    {
                        DemoArt::draw2D(imgX, imgY, imgW, imgH);
                    }
                }
                else
                {
                    DemoArt::drawSub(imgX, imgY, imgW, imgH, group_, c.action);
                }
                int descY = imgY + imgH + 10;
                int descH = c.rc.bottom - descY - 8;
                if (descH > 20)
                {
                    RECT db = MakeRect(c.rc.left + 6, descY, cw2 - 12, descH);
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

std::unique_ptr<Scene> CreateNetModeSelectScene(bool h)
{
    return std::make_unique<NetModeSelectScene>(h);
}