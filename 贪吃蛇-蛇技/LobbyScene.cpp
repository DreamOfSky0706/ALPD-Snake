#include "Scenes.h"
#include "App.h"
#include "DrawCore.h"
#include "NetClient.h"
#include <cstdio>

namespace
{
    struct TextInputState
    {
        double backHoldTimer{};
        bool backHolding{};
        bool selectAll{};
    };

    static void handleTextInput(App& app, char* buf, int maxLen, double dt, TextInputState& st)
    {
        int curLen = (int)strlen(buf);
        if ((GetKeyState(VK_CONTROL) & 0x8000) && app.input().pressed('A'))
        {
            st.selectAll = true;
            return;
        }
        bool backDown = app.input().down(VK_BACK);
        bool backPressed = app.input().pressed(VK_BACK);
        if (backPressed)
        {
            if (st.selectAll)
            {
                buf[0] = 0;
                st.selectAll = false;
                st.backHoldTimer = 0;
                st.backHolding = false;
                return;
            }
            if (curLen > 0)
            {
                buf[--curLen] = 0;
            }
            st.backHoldTimer = 0;
            st.backHolding = true;
            st.selectAll = false;
            return;
        }
        if (backDown && st.backHolding)
        {
            st.backHoldTimer += dt;
            if (st.backHoldTimer > 0.4)
            {
                static double ra = 0;
                ra += dt;
                while (ra >= 0.04)
                {
                    ra -= 0.04;
                    int l = (int)strlen(buf);
                    if (l > 0)
                    {
                        buf[l - 1] = 0;
                    }
                }
            }
        }
        if (!backDown)
        {
            st.backHolding = false;
            st.backHoldTimer = 0;
        }
        if ((GetKeyState(VK_CONTROL) & 0x8000) && app.input().pressed('V'))
        {
            if (st.selectAll)
            {
                buf[0] = 0;
                curLen = 0;
                st.selectAll = false;
            }
            if (OpenClipboard(NULL))
            {
                HANDLE hData = GetClipboardData(CF_TEXT);
                if (hData)
                {
                    const char* pText = (const char*)GlobalLock(hData);
                    if (pText)
                    {
                        curLen = (int)strlen(buf);
                        for (int i = 0; pText[i] && curLen < maxLen; ++i)
                        {
                            char c = pText[i];
                            if (c >= 32 && c < 127)
                            {
                                buf[curLen++] = c;
                            }
                        }
                        buf[curLen] = 0;
                        GlobalUnlock(hData);
                    }
                }
                CloseClipboard();
            }
            return;
        }
        if (GetKeyState(VK_CONTROL) & 0x8000)
        {
            return;
        }
        BYTE keyState[256];
        GetKeyboardState(keyState);
        for (int vk = 1; vk < 256; ++vk)
        {
            if (!app.input().pressed(vk))
            {
                continue;
            }
            if (vk == VK_BACK || vk == VK_RETURN || vk == VK_ESCAPE || vk == VK_TAB || vk == VK_SHIFT || vk == VK_CONTROL || vk == VK_MENU || vk == VK_LSHIFT || vk == VK_RSHIFT || vk == VK_LCONTROL || vk == VK_RCONTROL || vk == VK_LMENU || vk == VK_RMENU || vk == VK_CAPITAL || vk == VK_NUMLOCK || vk == VK_SCROLL || (vk >= VK_F1 && vk <= VK_F24) || vk == VK_INSERT || vk == VK_DELETE || vk == VK_HOME || vk == VK_END || vk == VK_PRIOR || vk == VK_NEXT || vk == VK_LEFT || vk == VK_RIGHT || vk == VK_UP || vk == VK_DOWN)
            {
                continue;
            }
            UINT sc = MapVirtualKey(vk, MAPVK_VK_TO_VSC);
            WORD ch = 0;
            int res = ToAscii((UINT)vk, sc, keyState, &ch, 0);
            if (res == 1)
            {
                char c = (char)(ch & 0xFF);
                if (c >= 32 && c < 127)
                {
                    if (st.selectAll)
                    {
                        buf[0] = 0;
                        curLen = 0;
                        st.selectAll = false;
                    }
                    curLen = (int)strlen(buf);
                    if (curLen < maxLen)
                    {
                        buf[curLen++] = c;
                        buf[curLen] = 0;
                    }
                }
            }
        }
    }

    struct RoomEntry
    {
        uint32_t id;
        uint32_t count;
        std::string name;
    };

    static void loadLobbySettings(char* ip, int maxIP, char* name, int maxName)
    {
        FILE* f = nullptr;
        fopen_s(&f, "lobby.cfg", "r");
        if (f)
        {
            char line[128];
            if (fgets(line, sizeof(line), f))
            {
                line[strcspn(line, "\r\n")] = 0;
                strncpy_s(ip, maxIP, line, _TRUNCATE);
            }
            if (fgets(line, sizeof(line), f))
            {
                line[strcspn(line, "\r\n")] = 0;
                strncpy_s(name, maxName, line, _TRUNCATE);
            }
            fclose(f);
        }
    }

    static void saveLobbySettings(const char* ip, const char* name)
    {
        FILE* f = nullptr;
        fopen_s(&f, "lobby.cfg", "w");
        if (f)
        {
            fprintf(f, "%s\n%s\n", ip, name);
            fclose(f);
        }
    }

    class LobbyScene final : public Scene
    {
        enum Page
        {
            PAGE_CONNECT,
            PAGE_ROOMS
        };
        Page page_{ PAGE_CONNECT };
        char serverIP_[64]{};
        int  serverPort_ = 10001;
        char playerName_[40]{};
        bool connecting_{};
        bool connectFail_{};
        std::vector<RoomEntry> rooms_;
        bool roomListLoaded_{};
        char newRoomName_[40] = "";
        int hovRoom_{ -1 };
        RECT backRc;
        RECT connectRc;
        RECT refreshRc;
        RECT createRc;
        RECT nameInputRc;
        RECT ipInputRc;
        RECT roomNameRc;
        int activeInput_{};
        std::wstring statusMsg_;
        double autoRefreshTimer_{};
        double elapsed_{};
        TextInputState tis_;

        void tryConnect(App& app)
        {
            if (strlen(playerName_) < 1)
            {
                statusMsg_ = L"请输入昵称";
                return;
            }
            statusMsg_ = L"连接中...";
            connecting_ = true;
            connectFail_ = false;
            char ip[64] = {};
            int port = serverPort_;
            strncpy_s(ip, serverIP_, 63);
            char* colon = strchr(ip, ':');
            if (colon)
            {
                *colon = '\0';
                int p = atoi(colon + 1);
                if (p > 0 && p < 65536)
                {
                    port = p;
                }
            }
            bool ok = NetClient::Get().connect(ip, port, playerName_);
            connecting_ = false;
            if (ok)
            {
                page_ = PAGE_ROOMS;
                statusMsg_.clear();
                refreshRooms();
                saveLobbySettings(serverIP_, playerName_);
            }
            else
            {
                connectFail_ = true;
                statusMsg_ = L"连接失败，请检查服务器地址或更换昵称后重试";
            }
        }

        void refreshRooms()
        {
            std::vector<std::tuple<uint32_t, uint32_t, std::string>> raw;
            roomListLoaded_ = NetClient::Get().getRoomList(raw);
            rooms_.clear();
            if (roomListLoaded_)
            {
                for (auto& [id, cnt, nm] : raw)
                {
                    rooms_.push_back({ id, cnt, nm });
                }
                statusMsg_.clear();
            }
            else
            {
                statusMsg_ = L"获取房间列表失败";
            }
        }

        void drawInputBox(const RECT& rc, const char* buf, bool active, bool selAll, const wchar_t* placeholder = nullptr)
        {
            setfillcolor(active ? RGB(22, 30, 50) : RGB(14, 18, 30));
            solidrectangle(rc.left, rc.top, rc.right, rc.bottom);
            setlinecolor(active ? RGB(90, 155, 255) : RGB(40, 55, 80));
            rectangle(rc.left, rc.top, rc.right, rc.bottom);
            wchar_t wbuf[80];
            MultiByteToWideChar(CP_ACP, 0, buf, -1, wbuf, 80);
            bool empty = strlen(buf) == 0;
            settextstyle(20, 0, _T("微软雅黑"));
            if (selAll && active && !empty)
            {
                int tw = textwidth(wbuf);
                setfillcolor(RGB(40, 70, 130));
                solidrectangle(rc.left + 6, rc.top + 4, rc.left + 10 + tw, rc.bottom - 4);
                settextcolor(RGB(255, 255, 255));
                outtextxy(rc.left + 8, rc.top + 8, wbuf);
            }
            else
            {
                if (empty && placeholder)
                {
                    settextcolor(RGB(80, 100, 130));
                    outtextxy(rc.left + 8, rc.top + 8, placeholder);
                }
                else
                {
                    settextcolor(RGB(220, 230, 250));
                    outtextxy(rc.left + 8, rc.top + 8, wbuf);
                }
                if (active && ((int)(elapsed_ * 2) % 2 == 0))
                {
                    int tw = empty ? 0 : textwidth(wbuf);
                    setlinecolor(RGB(160, 200, 255));
                    line(rc.left + 8 + tw + 2, rc.top + 6, rc.left + 8 + tw + 2, rc.bottom - 6);
                }
            }
        }

    public:
        LobbyScene()
        {
            strcpy_s(serverIP_, "111.231.112.136");
            strcpy_s(playerName_, "Player");
            loadLobbySettings(serverIP_, sizeof(serverIP_), playerName_, sizeof(playerName_));
            int cx = WINDOW_W / 2;
            nameInputRc = MakeRect(cx - 150, 280, 300, 38);
            ipInputRc = MakeRect(cx - 150, 360, 300, 38);
            connectRc = MakeRect(cx - 100, 440, 200, 48);
            refreshRc = MakeRect(WINDOW_W - 180, 90, 140, 38);
            createRc = MakeRect(WINDOW_W - 180, 140, 140, 38);
            roomNameRc = MakeRect(WINDOW_W - 340, 140, 150, 38);
            backRc = MakeRect(24, WINDOW_H - 64, 110, 42);
            if (NetClient::Get().isConnected())
            {
                page_ = PAGE_ROOMS;
            }
        }

        void onEnter(App& app) override
        {
            app.input().setRelativeMode(false);
        }

        void update(App& app, double dt) override
        {
            elapsed_ += dt;
            if (app.input().pressed(VK_ESCAPE))
            {
                if (page_ == PAGE_ROOMS)
                {
                    page_ = PAGE_CONNECT;
                    NetClient::Get().disconnect();
                }
                else
                {
                    app.openPlayMode();
                }
                return;
            }
            Vec2 mp = app.input().mousePos();
            if (page_ == PAGE_CONNECT)
            {
                if (app.input().leftPressed())
                {
                    int old = activeInput_;
                    if (PtInRect2(nameInputRc, mp))
                    {
                        activeInput_ = 1;
                    }
                    else if (PtInRect2(ipInputRc, mp))
                    {
                        activeInput_ = 2;
                    }
                    else if (PtInRect2(connectRc, mp))
                    {
                        tryConnect(app);
                        return;
                    }
                    else if (PtInRect2(backRc, mp))
                    {
                        app.openPlayMode();
                        return;
                    }
                    else
                    {
                        activeInput_ = 0;
                    }
                    if (activeInput_ != old)
                    {
                        tis_ = {};
                    }
                }
                if (activeInput_ > 0 && app.input().pressed(VK_RETURN))
                {
                    tryConnect(app);
                    return;
                }
                if (app.input().pressed(VK_TAB))
                {
                    activeInput_ = (activeInput_ == 1) ? 2 : 1;
                    tis_ = {};
                }
                if (activeInput_ == 1)
                {
                    handleTextInput(app, playerName_, 39, dt, tis_);
                }
                if (activeInput_ == 2)
                {
                    handleTextInput(app, serverIP_, 63, dt, tis_);
                }
            }
            else
            {
                if (app.input().leftPressed())
                {
                    int old = activeInput_;
                    if (PtInRect2(backRc, mp))
                    {
                        page_ = PAGE_CONNECT;
                        NetClient::Get().disconnect();
                        return;
                    }
                    else if (PtInRect2(refreshRc, mp))
                    {
                        refreshRooms();
                    }
                    else if (PtInRect2(createRc, mp))
                    {
                        char rn[40] = "Game Room";
                        if (strlen(newRoomName_) > 0)
                        {
                            strcpy_s(rn, newRoomName_);
                        }
                        if (NetClient::Get().createRoom(rn))
                        {
                            app.openRoom(true);
                            return;
                        }
                        else
                        {
                            statusMsg_ = L"创建房间失败";
                        }
                    }
                    else if (PtInRect2(roomNameRc, mp))
                    {
                        activeInput_ = 3;
                    }
                    else if (hovRoom_ >= 0 && hovRoom_ < (int)rooms_.size())
                    {
                        if (NetClient::Get().joinRoom(rooms_[hovRoom_].id))
                        {
                            app.openRoom(false);
                            return;
                        }
                        else
                        {
                            statusMsg_ = L"加入房间失败";
                        }
                    }
                    else
                    {
                        activeInput_ = 0;
                    }
                    if (activeInput_ != old)
                    {
                        tis_ = {};
                    }
                }
                if (activeInput_ == 3)
                {
                    handleTextInput(app, newRoomName_, 39, dt, tis_);
                }
                autoRefreshTimer_ += dt;
                if (autoRefreshTimer_ > 3.0)
                {
                    autoRefreshTimer_ = 0;
                    refreshRooms();
                }
            }
        }

        void render(App& app) override
        {
            DrawPageBg();
            Vec2 mp = app.input().mousePos();
            if (page_ == PAGE_CONNECT)
            {
                DrawCenteredX(WINDOW_W / 2, 100, 42, RGB(232, 238, 252), L"连接服务器");
                DrawCenteredX(WINDOW_W / 2, 160, 20, RGB(130, 152, 188), L"输入昵称和服务器地址");
                DrawStr(nameInputRc.left, nameInputRc.top - 22, 18, RGB(140, 160, 195), L"昵称");
                drawInputBox(nameInputRc, playerName_, activeInput_ == 1, tis_.selectAll && activeInput_ == 1);
                DrawStr(ipInputRc.left, ipInputRc.top - 22, 18, RGB(140, 160, 195), L"服务器地址");
                drawInputBox(ipInputRc, serverIP_, activeInput_ == 2, tis_.selectAll && activeInput_ == 2);
                DrawBtn(connectRc, L"连接", PtInRect2(connectRc, mp), RGB(72, 195, 130), 24);
                if (!statusMsg_.empty())
                {
                    DrawCenteredX(WINDOW_W / 2, 510, 20, connectFail_ ? RGB(255, 100, 100) : RGB(130, 200, 130), statusMsg_.c_str());
                }
                DrawBackBtn(PtInRect2(backRc, mp));
            }
            else
            {
                DrawCenteredX(WINDOW_W / 2, 30, 36, RGB(232, 238, 252), L"房间列表");
                {
                    std::wstring wn(NetClient::Get().myName().begin(), NetClient::Get().myName().end());
                    DrawStr(30, 40, 18, RGB(100, 130, 170), (L"已连接  昵称: " + wn).c_str());
                }
                DrawBtn(refreshRc, L"刷新", PtInRect2(refreshRc, mp), RGB(100, 165, 240), 18);
                drawInputBox(roomNameRc, newRoomName_, activeInput_ == 3, tis_.selectAll && activeInput_ == 3, L"房间名...");
                DrawBtn(createRc, L"创建房间", PtInRect2(createRc, mp), RGB(72, 195, 130), 18);
                hovRoom_ = -1;
                int listY = 200;
                for (int i = 0; i < (int)rooms_.size() && i < 12; ++i)
                {
                    RECT rc = MakeRect(80, listY + i * 52, WINDOW_W - 300, 46);
                    bool h = PtInRect2(rc, mp);
                    if (h)
                    {
                        hovRoom_ = i;
                    }
                    setfillcolor(h ? RGB(22, 32, 55) : RGB(14, 20, 34));
                    solidrectangle(rc.left, rc.top, rc.right, rc.bottom);
                    setlinecolor(h ? RGB(72, 110, 180) : RGB(35, 50, 78));
                    rectangle(rc.left, rc.top, rc.right, rc.bottom);
                    std::wstring wname(rooms_[i].name.begin(), rooms_[i].name.end());
                    DrawStr(rc.left + 16, rc.top + 6, 20, RGB(220, 230, 252), wname.c_str());
                    std::wstring info = L"ID:" + std::to_wstring(rooms_[i].id) + L"  人数:" + std::to_wstring(rooms_[i].count);
                    DrawStr(rc.left + 16, rc.top + 28, 16, RGB(130, 152, 188), info.c_str());
                    if (h)
                    {
                        DrawStr(rc.right - 80, rc.top + 12, 18, RGB(100, 200, 130), L"加入 →");
                    }
                }
                if (rooms_.empty())
                {
                    DrawCenteredX(WINDOW_W / 2, 350, 22, RGB(100, 120, 155), L"暂无房间，请创建一个");
                }
                if (!statusMsg_.empty())
                {
                    DrawCenteredX(WINDOW_W / 2, WINDOW_H - 100, 20, RGB(255, 140, 100), statusMsg_.c_str());
                }
                DrawBackBtn(PtInRect2(backRc, mp));
            }
        }
    };
}

std::unique_ptr<Scene> CreateLobbyScene()
{
    return std::make_unique<LobbyScene>();
}
