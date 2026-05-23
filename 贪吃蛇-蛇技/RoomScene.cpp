#include "Scenes.h"
#include "App.h"
#include "DrawCore.h"
#include "NetClient.h"
#include "NetCommon.h"

namespace
{
    static constexpr int MAX_PLAYERS = 6;

    struct PlayerSlot
    {
        bool occupied{};
        bool ready{};
        bool isHost{};
        std::wstring name;
    };

    class RoomScene final : public Scene
    {
        bool isHost_;
        bool myReady_{};
        PlayerSlot slots_[MAX_PLAYERS]{};
        RECT readyRc;
        RECT startRc;
        RECT leaveRc;
        double refreshTimer_{};
        std::wstring statusMsg_;

        void sendReady(bool r)
        {
            uint8_t msg = r ? NET_READY : NET_UNREADY;
            NetClient::Get().sendBinary((const char*)&msg, 1);
        }

        void updateSlotFromName(const std::string& name, bool ready)
        {
            std::wstring wn(name.begin(), name.end());
            for (int i = 0; i < MAX_PLAYERS; ++i)
            {
                if (slots_[i].occupied && slots_[i].name == wn)
                {
                    slots_[i].ready = ready;
                    return;
                }
            }
            for (int i = 1; i < MAX_PLAYERS; ++i)
            {
                if (!slots_[i].occupied)
                {
                    slots_[i].occupied = true;
                    slots_[i].name = wn;
                    slots_[i].ready = ready;
                    slots_[i].isHost = false;
                    return;
                }
            }
        }

        bool allPeersReady() const
        {
            int peers = 0;
            int rdy = 0;
            for (int i = 1; i < MAX_PLAYERS; ++i)
            {
                if (slots_[i].occupied)
                {
                    ++peers;
                    if (slots_[i].ready)
                    {
                        ++rdy;
                    }
                }
            }
            return peers > 0 && peers == rdy;
        }

        int totalPlayers() const
        {
            int c = 0;
            for (int i = 0; i < MAX_PLAYERS; ++i)
            {
                if (slots_[i].occupied)
                {
                    ++c;
                }
            }
            return c;
        }

        void buildAndSavePlayerList()
        {
            std::vector<std::string> names;
            for (int i = 0; i < MAX_PLAYERS; ++i)
            {
                if (slots_[i].occupied)
                {
                    names.push_back(std::string(slots_[i].name.begin(), slots_[i].name.end()));
                }
            }
            NetClient::Get().setPlayerList(names);
        }

        void broadcastPlayerList()
        {
            const auto& names = NetClient::Get().playerList();
            BinWriter w;
            w.putU8(0xF0);
            w.putU8((uint8_t)names.size());
            for (const auto& n : names)
            {
                w.putU8((uint8_t)std::min((int)n.size(), 39));
                w.write(n.c_str(), std::min((int)n.size(), 39));
            }
            NetClient::Get().sendBinary(w);
        }

    public:
        explicit RoomScene(bool host) : isHost_(host)
        {
            int cx = WINDOW_W / 2;
            readyRc = MakeRect(cx - 100, WINDOW_H - 140, 200, 48);
            startRc = MakeRect(cx - 100, WINDOW_H - 140, 200, 48);
            leaveRc = MakeRect(24, WINDOW_H - 64, 130, 42);
            std::wstring myN(NetClient::Get().myName().begin(), NetClient::Get().myName().end());
            slots_[0].occupied = true;
            slots_[0].name = myN;
            slots_[0].isHost = isHost_;
            slots_[0].ready = isHost_;
        }

        void onEnter(App& app) override
        {
            app.input().setRelativeMode(false);
        }

        void update(App& app, double dt) override
        {
            if (!NetClient::Get().isInRoom())
            {
                statusMsg_ = L"已断开连接";
                return;
            }
            NetClient::Get().pollMessages();
            std::string sender;
            std::vector<char> data;
            uint32_t len;
            while (NetClient::Get().popMessage(sender, data, len))
            {
                if (len < 1)
                {
                    continue;
                }
                uint8_t type = (uint8_t)data[0];
                if (type == NET_READY)
                {
                    updateSlotFromName(sender, true);
                }
                else if (type == NET_UNREADY)
                {
                    updateSlotFromName(sender, false);
                }
                else if (type == 0xF0 && !isHost_ && len >= 2)
                {
                    BinReader r(data.data() + 1, len - 1);
                    uint8_t pc = r.getU8();
                    std::vector<std::string> names;
                    for (uint8_t i = 0; i < pc; ++i)
                    {
                        uint8_t nl = r.getU8();
                        char nm[40] = {};
                        r.read(nm, nl);
                        nm[nl] = 0;
                        names.push_back(std::string(nm));
                    }
                    NetClient::Get().setPlayerList(names);
                }
                else if (type == NET_MODE_SEL && !isHost_)
                {
                    if (len >= sizeof(NetModeSelection))
                    {
                        NetModeSelection sel;
                        memcpy(&sel, data.data(), sizeof(sel));
                        if (sel.dim == 0)
                        {
                            app.openNetClassic(sel.diffOrExtra, false);
                        }
                        else if (sel.dim == 1)
                        {
                            app.openNetBattle2D(static_cast<Mode2D>(sel.modeIdx), false);
                        }
                        else
                        {
                            app.openNetBattle3D(static_cast<Mode3D>(sel.modeIdx), false);
                        }
                        return;
                    }
                }
            }
            refreshTimer_ += dt;
            if (refreshTimer_ > 2.0)
            {
                refreshTimer_ = 0;
                uint32_t memberCount = 0;
                std::vector<std::string> names;
                if (NetClient::Get().getRoomInfo(memberCount, names))
                {
                    for (const auto& n : names)
                    {
                        if (n == NetClient::Get().myName())
                        {
                            continue;
                        }
                        std::wstring wn(n.begin(), n.end());
                        bool found = false;
                        for (int i = 1; i < MAX_PLAYERS; ++i)
                        {
                            if (slots_[i].occupied && slots_[i].name == wn)
                            {
                                found = true;
                                break;
                            }
                        }
                        if (!found)
                        {
                            for (int i = 1; i < MAX_PLAYERS; ++i)
                            {
                                if (!slots_[i].occupied)
                                {
                                    slots_[i].occupied = true;
                                    slots_[i].name = wn;
                                    slots_[i].ready = false;
                                    slots_[i].isHost = false;
                                    break;
                                }
                            }
                        }
                    }
                    for (int i = 1; i < MAX_PLAYERS; ++i)
                    {
                        if (!slots_[i].occupied)
                        {
                            continue;
                        }
                        std::string narrow(slots_[i].name.begin(), slots_[i].name.end());
                        bool stillHere = false;
                        for (const auto& n : names)
                        {
                            if (n == narrow)
                            {
                                stillHere = true;
                                break;
                            }
                        }
                        if (!stillHere)
                        {
                            slots_[i] = {};
                        }
                    }
                }
            }
            Vec2 mp = app.input().mousePos();
            if (app.input().leftPressed())
            {
                if (PtInRect2(leaveRc, mp))
                {
                    NetClient::Get().leaveRoom();
                    app.openLobby();
                    return;
                }
                if (!isHost_ && PtInRect2(readyRc, mp))
                {
                    myReady_ = !myReady_;
                    slots_[0].ready = myReady_;
                    sendReady(myReady_);
                }
                if (isHost_ && allPeersReady() && PtInRect2(startRc, mp))
                {
                    buildAndSavePlayerList();
                    broadcastPlayerList();
                    app.openNetModeSelect(true);
                    return;
                }
            }
            if (app.input().pressed(VK_ESCAPE))
            {
                NetClient::Get().leaveRoom();
                app.openLobby();
                return;
            }
        }

        void render(App& app) override
        {
            DrawPageBg();
            Vec2 mp = app.input().mousePos();
            DrawCenteredX(WINDOW_W / 2, 30, 42, RGB(232, 238, 252), isHost_ ? L"等待玩家加入" : L"房间列表");
            DrawCenteredX(WINDOW_W / 2, 85, 22, RGB(100, 165, 240), (L"房间 ID: " + std::to_wstring(NetClient::Get().roomID()) + L"    玩家: " + std::to_wstring(totalPlayers()) + L"/" + std::to_wstring(MAX_PLAYERS)).c_str());
            int cardW = 240;
            int cardH = 160;
            int gapX = 30;
            int gapY = 20;
            int cols = 3;
            int totalW = cols * cardW + (cols - 1) * gapX;
            int sx = (WINDOW_W - totalW) / 2;
            int sy = 130;
            for (int i = 0; i < MAX_PLAYERS; ++i)
            {
                int col = i % cols;
                int row = i / cols;
                int x = sx + col * (cardW + gapX);
                int y = sy + row * (cardH + gapY);
                if (slots_[i].occupied)
                {
                    bool isMe = (i == 0);
                    COLORREF brd;
                    if (slots_[i].isHost)
                    {
                        brd = RGB(255, 190, 60);
                    }
                    else if (slots_[i].ready)
                    {
                        brd = RGB(72, 195, 130);
                    }
                    else
                    {
                        brd = RGB(50, 65, 95);
                    }
                    setfillcolor(RGB(16, 22, 38));
                    solidrectangle(x, y, x + cardW, y + cardH);
                    setlinecolor(brd);
                    rectangle(x, y, x + cardW, y + cardH);
                    if (slots_[i].isHost)
                    {
                        setlinecolor(RGB(255, 210, 80));
                        line(x + 1, y, x + cardW - 1, y);
                    }
                    DrawCenteredX(x + cardW / 2, y + 20, 22, RGB(230, 238, 255), slots_[i].name.c_str());
                    DrawCenteredX(x + cardW / 2, y + 55, 18, isMe ? RGB(110, 170, 255) : RGB(150, 168, 200), isMe ? L"（你）" : L"（对手）");
                    if (slots_[i].isHost)
                    {
                        DrawCenteredX(x + cardW / 2, y + 100, 22, RGB(255, 210, 80), L"房主");
                    }
                    else if (slots_[i].ready)
                    {
                        DrawCenteredX(x + cardW / 2, y + 100, 22, RGB(72, 230, 130), L"✓ 已准备");
                    }
                    else
                    {
                        DrawCenteredX(x + cardW / 2, y + 100, 22, RGB(180, 140, 90), L"○ 未准备");
                    }
                }
                else
                {
                    setfillcolor(RGB(12, 16, 26));
                    solidrectangle(x, y, x + cardW, y + cardH);
                    setlinecolor(RGB(28, 38, 55));
                    rectangle(x, y, x + cardW, y + cardH);
                    DrawCenteredX(x + cardW / 2, y + 65, 20, RGB(55, 70, 95), L"空位");
                }
            }
            if (!isHost_)
            {
                DrawBtn(readyRc, myReady_ ? L"取消准备" : L"准备", PtInRect2(readyRc, mp), myReady_ ? RGB(200, 130, 80) : RGB(72, 195, 130), 24);
            }
            if (isHost_)
            {
                bool cs = allPeersReady();
                DrawBtn(startRc, L"选择模式并开始", PtInRect2(startRc, mp) && cs, cs ? RGB(72, 195, 130) : RGB(60, 70, 90), 22);
                if (!cs)
                {
                    std::wstring hint = (totalPlayers() <= 1) ? L"等待其他玩家加入..." : L"等待所有玩家准备...";
                    DrawCenteredX(WINDOW_W / 2, WINDOW_H - 84, 18, RGB(130, 150, 185), hint.c_str());
                }
            }
            if (!statusMsg_.empty())
            {
                DrawCenteredX(WINDOW_W / 2, WINDOW_H - 180, 20, RGB(255, 140, 100), statusMsg_.c_str());
            }
            DrawBtn(leaveRc, L"离开房间", PtInRect2(leaveRc, mp), RGB(160, 80, 80), 18);
        }
    };
}

std::unique_ptr<Scene> CreateRoomScene(bool isHost)
{
    return std::make_unique<RoomScene>(isHost);
}