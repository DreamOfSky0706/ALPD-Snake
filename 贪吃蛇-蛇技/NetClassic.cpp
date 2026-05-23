#include "NetClassic.h"
#include "App.h"
#include "DrawCore.h"
#include "HUD.h"
#include "Overlay.h"
#include "NetClient.h"

NetClassicScene::NetClassicScene(int d, bool h) : diff_(d), isHost_(h)
{
    initGame();
}

void NetClassicScene::onEnter(App& app)
{
    app.input().setRelativeMode(false);
    if (localIdx_ < (int)players_.size())
    {
        players_[localIdx_].skin = BuildSkin(app.save().skinPattern, app.save().skinPrimary, app.save().skinSecondary);
    }
}

bool NetClassicScene::isWall(int gx, int gy) const
{
    for (const auto& w : walls_)
    {
        if (iround(w.x) == gx && iround(w.y) == gy)
        {
            return true;
        }
    }
    return false;
}

bool NetClassicScene::isFree(int gx, int gy) const
{
    if (gx < 0 || gx >= cols_ || gy < 0 || gy >= rows_)
    {
        return false;
    }
    if (isWall(gx, gy))
    {
        return false;
    }
    for (const auto& p : players_)
    {
        for (const auto& b : p.body)
        {
            if (iround(b.x) == gx && iround(b.y) == gy)
            {
                return false;
            }
        }
    }
    for (const auto& f : foods_)
    {
        if (iround(f.x) == gx && iround(f.y) == gy)
        {
            return false;
        }
    }
    return true;
}

void NetClassicScene::placeFoodBatch()
{
    int count = RandInt(batchMin_, batchMax_);
    foods_.clear();
    for (int c = 0; c < count; ++c)
    {
        for (int att = 0; att < 3000; ++att)
        {
            int fx = RandInt(0, cols_ - 1);
            int fy = RandInt(0, rows_ - 1);
            if (isFree(fx, fy))
            {
                foods_.push_back(Vec2(fx, fy));
                break;
            }
        }
    }
    if (foods_.empty())
    {
        for (int att = 0; att < 5000; ++att)
        {
            int fx = RandInt(0, cols_ - 1);
            int fy = RandInt(0, rows_ - 1);
            if (isFree(fx, fy))
            {
                foods_.push_back(Vec2(fx, fy));
                return;
            }
        }
    }
}

void NetClassicScene::resetSnake(ClassicSnake& sn)
{
    sn.body.clear();
    for (int att = 0; att < 3000; ++att)
    {
        int sx = RandInt(4, cols_ - 5);
        int sy = RandInt(4, rows_ - 5);
        bool ok = true;
        for (int i = 0; i < 5; ++i)
        {
            if (isWall(sx - i, sy))
            {
                ok = false;
                break;
            }
        }
        if (!ok)
        {
            continue;
        }
        for (int i = 0; i < 5; ++i)
        {
            sn.body.push_back(Vec2(sx - i, sy));
        }
        sn.dir = { 1,0 };
        sn.nextDir = { 1,0 };
        sn.moveTimer = 0;
        sn.invincibleTimer = INVINCIBLE_DUR;
        return;
    }
    for (int i = 0; i < 5; ++i)
    {
        sn.body.push_back(Vec2(cols_ / 2 - i, rows_ / 2));
    }
    sn.dir = { 1,0 };
    sn.nextDir = { 1,0 };
    sn.moveTimer = 0;
    sn.invincibleTimer = INVINCIBLE_DUR;
}

void NetClassicScene::initGame()
{
    offX_ = (WINDOW_W - cols_ * cellSize_) / 2;
    offY_ = (WINDOW_H - rows_ * cellSize_) / 2;
    foods_.clear();
    walls_.clear();
    if (diff_ == 0)
    {
        target_ = 45;
        moveInterval_ = 0.15;
        batchMin_ = 3;
        batchMax_ = 5;
        deadBecomesWall_ = false;
    }
    else if (diff_ == 1)
    {
        target_ = 35;
        moveInterval_ = 0.11;
        batchMin_ = 2;
        batchMax_ = 4;
        deadBecomesWall_ = true;
    }
    else
    {
        target_ = 40;
        moveInterval_ = 0.095;
        batchMin_ = 2;
        batchMax_ = 4;
        deadBecomesWall_ = false;
    }
    players_.clear();
    nameToIdx_.clear();
    const auto& names = NetClient::Get().playerList();
    numHumans_ = std::max(1, std::min((int)names.size(), 6));
    COLORREF pCols[] = { RGB(70,230,120),RGB(100,165,255),RGB(255,170,80),RGB(220,100,220),RGB(255,255,100),RGB(120,255,255) };
    for (int i = 0; i < numHumans_; ++i)
    {
        ClassicSnake cs;
        cs.name = std::wstring(names[i].begin(), names[i].end());
        cs.netName = names[i];
        cs.score = 0;
        cs.dead = false;
        cs.moveTimer = 0;
        cs.skin = { pCols[i % 6],BlendColor(pCols[i % 6],RGB(0,0,0),0.4),SkinPattern::Solid };
        cs.lives = (diff_ == 2) ? 1 : 5;
        int startY = rows_ / (numHumans_ + 1) * (i + 1);
        for (int j = 0; j < 5; ++j)
        {
            cs.body.push_back(Vec2(cols_ / 2 - j, startY));
        }
        cs.dir = { 1,0 };
        cs.nextDir = { 1,0 };
        cs.invincibleTimer = 0;
        players_.push_back(cs);
        nameToIdx_[names[i]] = i;
    }
    localIdx_ = 0;
    std::string myName = NetClient::Get().myName();
    for (int i = 0; i < (int)players_.size(); ++i)
    {
        if (players_[i].netName == myName)
        {
            localIdx_ = i;
            break;
        }
    }
    myDeathTime_ = -1;
    placeFoodBatch();
    elapsed_ = 0;
    gameOver_ = false;
    committed_ = false;
    broadcastTimer_ = 0;
    resultInited_ = false;
}

void NetClassicScene::drainMessages()
{
    std::string s;
    std::vector<char> d;
    uint32_t l;
    while (NetClient::Get().popMessage(s, d, l))
    {
    }
}

void NetClassicScene::update(App& app, double dt)
{
    NetClient::Get().pollMessages();
    if (gameOver_ && resultInited_)
    {
        if (isHost_)
        {
            drainMessages();
            broadcastTimer_ += dt;
            if (broadcastTimer_ >= BROADCAST_INTERVAL)
            {
                broadcastTimer_ = 0;
                hostBroadcast();
            }
        }
        else
        {
            std::string sender;
            std::vector<char> data;
            uint32_t len;
            while (NetClient::Get().popMessage(sender, data, len))
            {
                if (len >= 2 && (uint8_t)data[0] == NET_STATE)
                {
                    BinReader r(data.data() + 1, len - 1);
                    deserializeState(r);
                }
            }
        }
        Vec2 mp = app.input().mousePos();
        if (app.input().leftPressed() && PtInRect2(resultBackRc_, mp))
        {
            NetClient::Get().leaveRoom();
            app.openLobby();
            return;
        }
        return;
    }
    if (countdown_.isActive())
    {
        countdown_.update(dt);
        if (isHost_)
        {
            drainMessages();
            broadcastTimer_ += dt;
            if (broadcastTimer_ >= BROADCAST_INTERVAL)
            {
                broadcastTimer_ = 0;
                hostBroadcast();
            }
        }
        else
        {
            std::string sender;
            std::vector<char> data;
            uint32_t len;
            while (NetClient::Get().popMessage(sender, data, len))
            {
                if (len >= 2 && (uint8_t)data[0] == NET_STATE)
                {
                    BinReader r(data.data() + 1, len - 1);
                    deserializeState(r);
                }
            }
        }
        return;
    }
    if (isHost_)
    {
        hostUpdate(app, dt);
    }
    else
    {
        clientUpdate(app, dt);
    }
}

void NetClassicScene::hostUpdate(App& app, double dt)
{
    if (gameOver_)
    {
        broadcastTimer_ += dt;
        if (broadcastTimer_ >= BROADCAST_INTERVAL)
        {
            broadcastTimer_ = 0;
            hostBroadcast();
        }
        drainMessages();
        return;
    }
    elapsed_ += dt;
    {
        ClassicSnake& me = players_[localIdx_];
        if (!me.dead)
        {
            if (app.input().pressed(VK_UP) && me.dir.y == 0)
            {
                me.nextDir = { 0,-1 };
            }
            if (app.input().pressed(VK_DOWN) && me.dir.y == 0)
            {
                me.nextDir = { 0,1 };
            }
            if (app.input().pressed(VK_LEFT) && me.dir.x == 0)
            {
                me.nextDir = { -1,0 };
            }
            if (app.input().pressed(VK_RIGHT) && me.dir.x == 0)
            {
                me.nextDir = { 1,0 };
            }
        }
    }
    std::string sender;
    std::vector<char> data;
    uint32_t len;
    while (NetClient::Get().popMessage(sender, data, len))
    {
        if (len >= sizeof(NetInputClassic) && (uint8_t)data[0] == NET_INPUT)
        {
            NetInputClassic inp;
            memcpy(&inp, data.data(), sizeof(inp));
            auto it = nameToIdx_.find(sender);
            if (it != nameToIdx_.end())
            {
                int idx = it->second;
                if (idx >= 0 && idx < (int)players_.size() && !players_[idx].dead)
                {
                    Vec2 nd(inp.dx, inp.dy);
                    if (nd.x != 0 && players_[idx].dir.x == 0)
                    {
                        players_[idx].nextDir = nd;
                    }
                    if (nd.y != 0 && players_[idx].dir.y == 0)
                    {
                        players_[idx].nextDir = nd;
                    }
                }
            }
        }
    }
    for (auto& sn : players_)
    {
        if (sn.dead)
        {
            continue;
        }
        if (sn.invincibleTimer > 0)
        {
            sn.invincibleTimer -= dt;
        }
        sn.moveTimer += dt;
        if (sn.moveTimer < moveInterval_)
        {
            continue;
        }
        sn.moveTimer -= moveInterval_;
        sn.dir = sn.nextDir;
        Vec2 nh = sn.body[0] + sn.dir;
        int nx = iround(nh.x);
        int ny = iround(nh.y);
        if (sn.invincibleTimer > 0)
        {
            if (nx < 0)
            {
                nx = cols_ - 1;
            }
            if (nx >= cols_)
            {
                nx = 0;
            }
            if (ny < 0)
            {
                ny = rows_ - 1;
            }
            if (ny >= rows_)
            {
                ny = 0;
            }
            nh = Vec2(nx, ny);
            if (isWall(nx, ny))
            {
                sn.body.insert(sn.body.begin(), nh);
                sn.body.pop_back();
                continue;
            }
        }
        else
        {
            bool hitWall = (nx < 0 || nx >= cols_ || ny < 0 || ny >= rows_ || isWall(nx, ny));
            bool hitBody = false;
            for (const auto& p : players_)
            {
                for (const auto& b : p.body)
                {
                    if (iround(b.x) == nx && iround(b.y) == ny)
                    {
                        hitBody = true;
                        break;
                    }
                }
            }
            if (hitWall || hitBody)
            {
                if (deadBecomesWall_)
                {
                    for (const auto& b : sn.body)
                    {
                        walls_.push_back(b);
                    }
                }
                else
                {
                    for (const auto& b : sn.body)
                    {
                        foods_.push_back(b);
                    }
                }
                sn.lives--;
                if (sn.lives <= 0)
                {
                    sn.dead = true;
                    if (&sn == &players_[localIdx_] && myDeathTime_ < 0)
                    {
                        myDeathTime_ = elapsed_;
                    }
                }
                else
                {
                    resetSnake(sn);
                }
                continue;
            }
        }
        sn.body.insert(sn.body.begin(), nh);
        bool ate = false;
        for (int fi = (int)foods_.size() - 1; fi >= 0; --fi)
        {
            if (iround(foods_[fi].x) == nx && iround(foods_[fi].y) == ny)
            {
                sn.score++;
                foods_.erase(foods_.begin() + fi);
                ate = true;
                break;
            }
        }
        if (!ate)
        {
            sn.body.pop_back();
        }
        if (foods_.empty())
        {
            placeFoodBatch();
        }
    }
    int alive = 0;
    for (const auto& p : players_)
    {
        if (!p.dead)
        {
            ++alive;
        }
    }
    if (alive <= (numHumans_ > 1 ? 1 : 0))
    {
        gameOver_ = true;
    }
    for (const auto& p : players_)
    {
        if (!p.dead && p.score >= target_)
        {
            gameOver_ = true;
            break;
        }
    }
    broadcastTimer_ += dt;
    if (broadcastTimer_ >= BROADCAST_INTERVAL)
    {
        broadcastTimer_ = 0;
        hostBroadcast();
    }
    if (gameOver_)
    {
        hostBroadcast();
    }
}

void NetClassicScene::clientUpdate(App& app, double dt)
{
    if (app.input().pressed(VK_ESCAPE))
    {
        NetClient::Get().leaveRoom();
        app.openLobby();
        return;
    }
    (void)dt;
    NetInputClassic inp;
    inp.type = NET_INPUT;
    inp.dx = 0;
    inp.dy = 0;
    if (app.input().pressed(VK_UP))
    {
        inp.dx = 0;
        inp.dy = -1;
    }
    if (app.input().pressed(VK_DOWN))
    {
        inp.dx = 0;
        inp.dy = 1;
    }
    if (app.input().pressed(VK_LEFT))
    {
        inp.dx = -1;
        inp.dy = 0;
    }
    if (app.input().pressed(VK_RIGHT))
    {
        inp.dx = 1;
        inp.dy = 0;
    }
    if (inp.dx != 0 || inp.dy != 0)
    {
        NetClient::Get().sendBinary((const char*)&inp, sizeof(inp));
    }
    std::string sender;
    std::vector<char> data;
    uint32_t len;
    while (NetClient::Get().popMessage(sender, data, len))
    {
        if (len >= 2 && (uint8_t)data[0] == NET_STATE)
        {
            BinReader r(data.data() + 1, len - 1);
            deserializeState(r);
            if (localIdx_ >= 0 && localIdx_ < (int)players_.size() && players_[localIdx_].dead && myDeathTime_ < 0)
            {
                myDeathTime_ = elapsed_;
            }
            std::string myName = NetClient::Get().myName();
            for (int i = 0; i < (int)players_.size(); ++i)
            {
                if (players_[i].netName == myName)
                {
                    localIdx_ = i;
                    break;
                }
            }
        }
    }
}

void NetClassicScene::hostBroadcast()
{
    BinWriter w;
    w.putU8(NET_STATE);
    serializeState(w);
    NetClient::Get().sendBinary(w);
}

void NetClassicScene::serializeState(BinWriter& w) const
{
    w.putF((float)elapsed_);
    w.putU8(gameOver_ ? 1 : 0);
    w.putU16((uint16_t)target_);
    w.putU8((uint8_t)diff_);
    w.putU8((uint8_t)players_.size());
    for (const auto& p : players_)
    {
        w.putU8(p.dead ? 1 : 0);
        w.putU16((uint16_t)p.score);
        w.putU8((uint8_t)p.lives);
        w.putF((float)p.invincibleTimer);
        w.putU16((uint16_t)p.body.size());
        for (const auto& b : p.body)
        {
            w.putI16((int16_t)iround(b.x));
            w.putI16((int16_t)iround(b.y));
        }
        w.putF((float)p.dir.x);
        w.putF((float)p.dir.y);
        w.putU8(GetRValue(p.skin.primary));
        w.putU8(GetGValue(p.skin.primary));
        w.putU8(GetBValue(p.skin.primary));
        w.putU8(GetRValue(p.skin.secondary));
        w.putU8(GetGValue(p.skin.secondary));
        w.putU8(GetBValue(p.skin.secondary));
        w.putU8((uint8_t)p.skin.pattern);
        uint8_t nl = (uint8_t)std::min((int)p.netName.size(), 39);
        w.putU8(nl);
        w.write(p.netName.c_str(), nl);
    }
    w.putU16((uint16_t)foods_.size());
    for (const auto& f : foods_)
    {
        w.putI16((int16_t)iround(f.x));
        w.putI16((int16_t)iround(f.y));
    }
    w.putU16((uint16_t)walls_.size());
    for (const auto& wl : walls_)
    {
        w.putI16((int16_t)iround(wl.x));
        w.putI16((int16_t)iround(wl.y));
    }
}

void NetClassicScene::deserializeState(BinReader& r)
{
    elapsed_ = r.getF();
    gameOver_ = r.getU8() != 0;
    target_ = r.getU16();
    diff_ = r.getU8();
    uint8_t pc = r.getU8();
    players_.resize(pc);
    nameToIdx_.clear();
    for (uint8_t i = 0; i < pc; ++i)
    {
        ClassicSnake& p = players_[i];
        p.dead = r.getU8() != 0;
        p.score = r.getU16();
        p.lives = r.getU8();
        p.invincibleTimer = r.getF();
        uint16_t bc = r.getU16();
        p.body.resize(bc);
        for (uint16_t j = 0; j < bc; ++j)
        {
            p.body[j].x = r.getI16();
            p.body[j].y = r.getI16();
        }
        p.dir.x = r.getF();
        p.dir.y = r.getF();
        uint8_t pr = r.getU8();
        uint8_t pg = r.getU8();
        uint8_t pb = r.getU8();
        uint8_t sr = r.getU8();
        uint8_t sg = r.getU8();
        uint8_t sb = r.getU8();
        p.skin.primary = RGB(pr, pg, pb);
        p.skin.secondary = RGB(sr, sg, sb);
        p.skin.pattern = (SkinPattern)r.getU8();
        uint8_t nl = r.getU8();
        char nm[40] = {};
        r.read(nm, nl);
        nm[nl] = 0;
        p.netName = std::string(nm);
        p.name = std::wstring(p.netName.begin(), p.netName.end());
        nameToIdx_[p.netName] = i;
    }
    foods_.clear();
    uint16_t fc = r.getU16();
    for (uint16_t i = 0; i < fc; ++i)
    {
        Vec2 f;
        f.x = r.getI16();
        f.y = r.getI16();
        foods_.push_back(f);
    }
    walls_.clear();
    if (!r.eof())
    {
        uint16_t wc = r.getU16();
        for (uint16_t i = 0; i < wc; ++i)
        {
            Vec2 wl;
            wl.x = r.getI16();
            wl.y = r.getI16();
            walls_.push_back(wl);
        }
    }
}

void NetClassicScene::render(App& app)
{
    setfillcolor(RGB(11, 16, 24));
    solidrectangle(0, 0, WINDOW_W, WINDOW_H);
    drawGrid();
    {
        int mins = (int)elapsed_ / 60;
        int secs = (int)elapsed_ % 60;
        wchar_t tbuf[16];
        swprintf_s(tbuf, L"%02d:%02d", mins, secs);
        HUD_TextCenter(WINDOW_W / 2, 10, 24, RGB(200, 215, 240), tbuf);
    }
    for (const auto& w : walls_)
    {
        int px = offX_ + iround(w.x) * cellSize_;
        int py = offY_ + iround(w.y) * cellSize_;
        setfillcolor(RGB(48, 36, 36));
        solidrectangle(px + 1, py + 1, px + cellSize_ - 1, py + cellSize_ - 1);
    }
    for (const auto& f : foods_)
    {
        int fx = offX_ + iround(f.x) * cellSize_;
        int fy = offY_ + iround(f.y) * cellSize_;
        setfillcolor(RGB(200, 160, 50));
        solidrectangle(fx + 3, fy + 3, fx + cellSize_ - 3, fy + cellSize_ - 3);
    }
    for (int pi = 0; pi < (int)players_.size(); ++pi)
    {
        const ClassicSnake& sn = players_[pi];
        int total = (int)sn.body.size();
        bool blink = sn.invincibleTimer > 0 && ((int)(elapsed_ * 6) % 2 == 0);
        for (int i = total - 1; i >= 0; --i)
        {
            COLORREF col = SkinColor(sn.skin, i, total);
            if (sn.dead)
            {
                col = BlendColor(col, RGB(80, 20, 20), 0.5);
            }
            if (blink)
            {
                col = BlendColor(col, RGB(255, 255, 255), 0.5);
            }
            setfillcolor(col);
            int px = offX_ + iround(sn.body[i].x) * cellSize_;
            int py = offY_ + iround(sn.body[i].y) * cellSize_;
            solidrectangle(px + 1, py + 1, px + cellSize_ - 1, py + cellSize_ - 1);
            if (i == 0)
            {
                setlinecolor(RGB(240, 244, 255));
                rectangle(px, py, px + cellSize_, py + cellSize_);
            }
        }
        if (!sn.body.empty())
        {
            int sx = offX_ + iround(sn.body[0].x) * cellSize_ + cellSize_ / 2;
            int sy = offY_ + iround(sn.body[0].y) * cellSize_ - 14;
            bool isMe = (pi == localIdx_);
            DrawCenteredX(sx, sy, 13, isMe ? RGB(115, 252, 168) : sn.skin.primary, (isMe ? (sn.name + L"(你)") : sn.name).c_str());
        }
    }
    HUD_Text(16, 40, 22, RGB(235, 242, 255), L"联机经典模式");
    int hy = 68;
    for (int i = 0; i < (int)players_.size(); ++i)
    {
        COLORREF col = (i == localIdx_) ? RGB(115, 252, 168) : players_[i].skin.primary;
        std::wstring info = players_[i].name + L": " + std::to_wstring(players_[i].score) + L"/" + std::to_wstring(target_);
        info += L"  ♥" + std::to_wstring(players_[i].lives);
        if (players_[i].dead)
        {
            info += L" [阵亡]";
        }
        if (players_[i].invincibleTimer > 0)
        {
            info += L" [无敌]";
        }
        HUD_Text(16, hy, 17, col, info);
        hy += 22;
    }
    HUD_Text(16, hy + 4, 17, RGB(110, 130, 168), isHost_ ? L"[主机] 方向键控制" : L"[客户端] 方向键控制");
    if (gameOver_)
    {
        bool iWon = false;
        if (localIdx_ >= 0 && localIdx_ < (int)players_.size())
        {
            if (!players_[localIdx_].dead && players_[localIdx_].score >= target_)
            {
                iWon = true;
            }
            else if (!players_[localIdx_].dead)
            {
                int alive = 0;
                for (const auto& p : players_)
                {
                    if (!p.dead)
                    {
                        ++alive;
                    }
                }
                if (alive <= 1)
                {
                    iWon = true;
                }
            }
        }
        std::vector<std::pair<std::wstring, std::wstring>> stats;
        stats.push_back({ L"模式", L"联机 · 经典" });
        stats.push_back({ L"结果", iWon ? L"胜利" : L"失败" });
        for (int i = 0; i < (int)players_.size(); ++i)
        {
            stats.push_back({ players_[i].name, std::to_wstring(players_[i].score) + L"/" + std::to_wstring(target_) });
        }
        if (myDeathTime_ < 0)
        {
            if (localIdx_ >= 0 && localIdx_ < (int)players_.size() && players_[localIdx_].dead)
            {
                const_cast<NetClassicScene*>(this)->myDeathTime_ = elapsed_;
            }
            else
            {
                const_cast<NetClassicScene*>(this)->myDeathTime_ = elapsed_;
            }
        }
        double survTime = (myDeathTime_ >= 0) ? myDeathTime_ : elapsed_;
        stats.push_back({ L"存活时间", ToWStr(survTime, 1) + L" 秒" });
        RECT box = DrawResultScreen(iWon ? L"胜利" : L"失败", iWon ? RGB(115, 252, 168) : RGB(252, 125, 125), stats, L"", true);
        resultBackRc_ = MakeRect((box.left + box.right) / 2 - 80, box.bottom - 58, 160, 44);
        resultInited_ = true;
        Vec2 mp = app.input().mousePos();
        DrawBtn(resultBackRc_, L"返回大厅", PtInRect2(resultBackRc_, mp), RGB(100, 165, 240), 22);
    }
    countdown_.draw();
}

void NetClassicScene::drawGrid() const
{
    setlinecolor(RGB(16, 22, 34));
    for (int x = 0; x <= cols_; ++x)
    {
        line(offX_ + x * cellSize_, offY_, offX_ + x * cellSize_, offY_ + rows_ * cellSize_);
    }
    for (int y = 0; y <= rows_; ++y)
    {
        line(offX_, offY_ + y * cellSize_, offX_ + cols_ * cellSize_, offY_ + y * cellSize_);
    }
    setlinecolor(RGB(50, 65, 95));
    rectangle(offX_ - 1, offY_ - 1, offX_ + cols_ * cellSize_ + 1, offY_ + rows_ * cellSize_ + 1);
}

std::unique_ptr<Scene> CreateNetClassicScene(int diff, bool h)
{
    return std::make_unique<NetClassicScene>(diff, h);
}
