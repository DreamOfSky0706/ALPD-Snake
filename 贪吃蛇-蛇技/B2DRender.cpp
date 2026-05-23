#include "B2DScene.h"
#include "HUD.h"
#include "Overlay.h"
#include "SnakeDraw.h"
#include "GameTypes.h"
#include "SnakeNames.h"

void Battle2DScene::drawWorld() const
{
    setfillcolor(RGB(11, 16, 24));
    solidrectangle(0, 0, VIEW_W, WINDOW_H);
    setlinecolor(RGB(17, 26, 40));
    double grid = 130;
    double sx = std::floor((camera.x - VIEW_W * 0.5) / grid) * grid;
    for (double x = sx; x <= camera.x + VIEW_W * 0.5 + grid; x += grid)
    {
        Vec2 a = toScr(Vec2(x, 0));
        if (a.x >= 0 && a.x <= VIEW_W)
        {
            line(iround(a.x), 0, iround(a.x), WINDOW_H);
        }
    }
    double sy = std::floor((camera.y - WINDOW_H * 0.5) / grid) * grid;
    for (double y = sy; y <= camera.y + WINDOW_H * 0.5 + grid; y += grid)
    {
        Vec2 a = toScr(Vec2(0, y));
        if (a.y >= 0 && a.y <= WINDOW_H)
        {
            line(0, iround(a.y), VIEW_W, iround(a.y));
        }
    }
    Vec2 tl = toScr(Vec2(0, 0));
    Vec2 br = toScr(Vec2(worldW, worldH));
    setlinecolor(RGB(85, 55, 55));
    for (int t = 0; t < 3; ++t)
    {
        rectangle(iround(tl.x) - t, iround(tl.y) - t, iround(br.x) + t, iround(br.y) + t);
    }
    if (mode == Mode2D::Storm)
    {
        Vec2 c = toScr(stormCenter);
        setlinecolor(stormPaused ? RGB(80, 185, 110) : RGB(215, 90, 75));
        circle(iround(c.x), iround(c.y), iround(stormRadius));
        setlinecolor(RGB(170, 50, 42));
        circle(iround(c.x), iround(c.y), iround(stormRadius) + 2);
        if (!stormPaused)
        {
            Vec2 nc = toScr(stormNextCenter);
            setlinecolor(RGB(255, 255, 255));
            circle(iround(nc.x), iround(nc.y), iround(stormNextRadius));
        }
        if (stormPaused)
        {
            Vec2 nc = toScr(stormNextCenter);
            int nrr = iround(stormNextRadius);
            setlinecolor(RGB(200, 200, 220));
            for (int a = 0; a < 360; a += 6)
            {
                double r1 = a * PI / 180.0;
                double r2 = (a + 3) * PI / 180.0;
                line(iround(nc.x + std::cos(r1) * nrr), iround(nc.y + std::sin(r1) * nrr), iround(nc.x + std::cos(r2) * nrr), iround(nc.y + std::sin(r2) * nrr));
            }
        }
    }
    if (mode == Mode2D::Fog)
    {
        Vec2 c = toScr(fogStormCenter);
        setlinecolor(fogStormPaused ? RGB(60, 140, 90) : RGB(180, 75, 60));
        circle(iround(c.x), iround(c.y), iround(fogStormRadius));
        if (fogStormPaused)
        {
            Vec2 nc = toScr(fogStormNextCenter);
            int nrr = iround(fogStormNextRadius);
            setlinecolor(RGB(180, 180, 200));
            for (int a = 0; a < 360; a += 8)
            {
                double r1 = a * PI / 180.0;
                double r2 = (a + 4) * PI / 180.0;
                line(iround(nc.x + std::cos(r1) * nrr), iround(nc.y + std::sin(r1) * nrr), iround(nc.x + std::cos(r2) * nrr), iround(nc.y + std::sin(r2) * nrr));
            }
        }
    }
    if (mode == Mode2D::Beacon)
    {
        for (const auto& b : beacons)
        {
            Vec2 s = toScr(b);
            if (!onScr(s, 200))
            {
                continue;
            }
            setlinecolor(RGB(240, 205, 82));
            circle(iround(s.x), iround(s.y), 165);
            circle(iround(s.x), iround(s.y), 155);
            setfillcolor(RGB(255, 202, 75));
            solidcircle(iround(s.x), iround(s.y), 10);
        }
    }
    if (mode == Mode2D::Portal)
    {
        for (const auto& pp : portals)
        {
            COLORREF wc = PortalColor(pp.colorIdx);
            COLORREF wd = BlendColor(wc, RGB(0, 0, 0), 0.55);
            for (int side = 0; side < 2; ++side)
            {
                Vec2 gp = (side == 0) ? pp.a : pp.b;
                Vec2 sg = toScr(gp);
                if (!onScr(sg, 100))
                {
                    continue;
                }
                setlinecolor(wc);
                circle(iround(sg.x), iround(sg.y), 36);
                circle(iround(sg.x), iround(sg.y), 48);
                setfillcolor(wd);
                solidcircle(iround(sg.x), iround(sg.y), 14);
            }
        }
    }
    if (mode == Mode2D::Gravity)
    {
        for (const auto& gw : gravWells)
        {
            Vec2 s = toScr(gw.pos);
            if (!onScr(s, gw.radius + 50))
            {
                continue;
            }
            for (int ring = 4; ring >= 0; --ring)
            {
                int a = 35 + ring * 18;
                setlinecolor(RGB(a / 2, a / 3, a));
                circle(iround(s.x), iround(s.y), iround(gw.radius * (0.2 + ring * 0.2)));
            }
            setfillcolor(RGB(200, 40, 60));
            solidcircle(iround(s.x), iround(s.y), 10);
            setfillcolor(RGB(255, 100, 120));
            solidcircle(iround(s.x), iround(s.y), 5);
            setlinecolor(RGB(255, 60, 60));
            circle(iround(s.x), iround(s.y), 18);
        }
    }
    for (const auto& f : foods)
    {
        if (mode == Mode2D::Fog)
        {
            const Snake2D* pl = playerSnake();
            if (pl && DistSq(pl->body[0], f.pos) > pl->visionRadius * pl->visionRadius)
            {
                continue;
            }
        }
        Vec2 s = toScr(f.pos);
        if (!onScr(s, 20))
        {
            continue;
        }
        setfillcolor(f.color);
        solidcircle(iround(s.x), iround(s.y), std::max(2, iround(f.radius)));
    }
    for (const auto& sn : snakes)
    {
        if (!sn.alive || sn.body.empty())
        {
            continue;
        }
        double gapThresh = sn.spacing * 6;
        double gapThreshSq = gapThresh * gapThresh;
        bool hasGap = false;
        for (size_t i = 1; i < sn.body.size(); ++i)
        {
            if (DistSq(sn.body[i - 1], sn.body[i]) > gapThreshSq)
            {
                hasGap = true;
                break;
            }
        }
        if (!hasGap)
        {
            DrawSnake2D(sn.body, sn.radius, sn.skin, sn.dir, true, false, camera, sn.anchor);
        }
        else
        {
            std::vector<Vec2> seg;
            size_t segStart = 0;
            seg.push_back(sn.body[0]);
            for (size_t i = 1; i < sn.body.size(); ++i)
            {
                if (DistSq(sn.body[i - 1], sn.body[i]) > gapThreshSq)
                {
                    if (seg.size() >= 2)
                    {
                        DrawSnake2D(seg, sn.radius, sn.skin, sn.dir, (segStart == 0), false, camera, sn.anchor);
                    }
                    seg.clear();
                    segStart = i;
                }
                seg.push_back(sn.body[i]);
            }
            if (seg.size() >= 2)
            {
                DrawSnake2D(seg, sn.radius, sn.skin, sn.dir, false, false, camera, sn.anchor);
            }
        }
    }
    if (mode == Mode2D::Fog)
    {
        const Snake2D* pl = playerSnake();
        if (pl && pl->alive)
        {
            double vr = pl->visionRadius;
            Vec2 center(VIEW_W * 0.5, WINDOW_H * 0.5);
            setfillcolor(RGB(6, 8, 14));
            solidrectangle(0, 0, VIEW_W, std::max(0, iround(center.y - vr)));
            solidrectangle(0, std::min(WINDOW_H, iround(center.y + vr)), VIEW_W, WINDOW_H);
            for (int dy = iround(-vr); dy <= iround(vr); dy += 3)
            {
                int sy2 = iround(center.y) + dy;
                if (sy2 < 0 || sy2 >= WINDOW_H)
                {
                    continue;
                }
                double lr = std::sqrt(std::max(0.0, vr * vr - (double)dy * dy));
                int le = iround(center.x - lr);
                int re = iround(center.x + lr);
                if (le > 0)
                {
                    solidrectangle(0, sy2, le, sy2 + 3);
                }
                if (re < VIEW_W)
                {
                    solidrectangle(re, sy2, VIEW_W, sy2 + 3);
                }
            }
        }
    }
    setlinecolor(RGB(175, 190, 210));
    int cx = VIEW_W / 2;
    int cy = WINDOW_H / 2;
    line(cx - 10, cy, cx - 4, cy);
    line(cx + 4, cy, cx + 10, cy);
    line(cx, cy - 10, cx, cy - 4);
    line(cx, cy + 4, cx, cy + 10);
}

void Battle2DScene::drawMiniMap() const
{
    int mw = 200;
    int mh = 160;
    int mx = VIEW_W - mw - 14;
    int my = WINDOW_H - mh - 14;
    HUD_Box(mx, my, mw, mh, RGB(8, 12, 18), 0.55);
    setlinecolor(RGB(42, 65, 105));
    rectangle(mx, my, mx + mw, my + mh);
    HUD_Text(mx + 6, my + 4, 15, RGB(160, 180, 210), L"小地图");
    RECT map = MakeRect(mx + 6, my + 24, mw - 12, mh - 30);
    setfillcolor(RGB(12, 18, 26));
    solidrectangle(map.left, map.top, map.right, map.bottom);
    setlinecolor(RGB(50, 78, 118));
    rectangle(map.left, map.top, map.right, map.bottom);
    auto mini = [&](const Vec2& p)
        {
            return Vec2(map.left + (p.x / worldW) * (map.right - map.left), map.top + (p.y / worldH) * (map.bottom - map.top));
        };
    if (mode == Mode2D::Storm)
    {
        Vec2 mc = mini(stormCenter);
        double mr = stormRadius / worldW * (map.right - map.left);
        setlinecolor(stormPaused ? RGB(78, 158, 98) : RGB(198, 78, 68));
        circle(iround(mc.x), iround(mc.y), std::max(3, iround(mr)));
        Vec2 mnc = mini(stormNextCenter);
        int nrr = std::max(3, iround(stormNextRadius / worldW * (map.right - map.left)));
        setlinecolor(RGB(200, 200, 220));
        for (int a = 0; a < 360; a += 10)
        {
            double r1 = a * PI / 180.0;
            double r2 = (a + 5) * PI / 180.0;
            line(iround(mnc.x + std::cos(r1) * nrr), iround(mnc.y + std::sin(r1) * nrr), iround(mnc.x + std::cos(r2) * nrr), iround(mnc.y + std::sin(r2) * nrr));
        }
    }
    if (mode == Mode2D::Fog)
    {
        Vec2 mc = mini(fogStormCenter);
        double mr = fogStormRadius / worldW * (map.right - map.left);
        setlinecolor(fogStormPaused ? RGB(60, 130, 85) : RGB(175, 70, 55));
        circle(iround(mc.x), iround(mc.y), std::max(3, iround(mr)));
        Vec2 mnc = mini(fogStormNextCenter);
        int nrr = std::max(3, iround(fogStormNextRadius / worldW * (map.right - map.left)));
        setlinecolor(RGB(160, 160, 180));
        for (int a = 0; a < 360; a += 12)
        {
            double r1 = a * PI / 180.0;
            double r2 = (a + 6) * PI / 180.0;
            line(iround(mnc.x + std::cos(r1) * nrr), iround(mnc.y + std::sin(r1) * nrr), iround(mnc.x + std::cos(r2) * nrr), iround(mnc.y + std::sin(r2) * nrr));
        }
    }
    for (const auto& f : foods)
    {
        if (!f.big)
        {
            continue;
        }
        if (mode == Mode2D::Fog)
        {
            const Snake2D* pl = playerSnake();
            if (pl && DistSq(pl->body[0], f.pos) > pl->visionRadius * pl->visionRadius)
            {
                continue;
            }
        }
        Vec2 m = mini(f.pos);
        setfillcolor(RGB(255, 188, 60));
        solidcircle(iround(m.x), iround(m.y), 1);
    }
    if (mode == Mode2D::Beacon)
    {
        for (const auto& b : beacons)
        {
            Vec2 m = mini(b);
            setfillcolor(RGB(255, 202, 75));
            solidcircle(iround(m.x), iround(m.y), 3);
        }
    }
    if (mode == Mode2D::Portal)
    {
        for (const auto& pp : portals)
        {
            COLORREF wc = PortalColor(pp.colorIdx);
            Vec2 ma = mini(pp.a);
            Vec2 mb = mini(pp.b);
            setfillcolor(wc);
            solidcircle(iround(ma.x), iround(ma.y), 3);
            solidcircle(iround(mb.x), iround(mb.y), 3);
            setlinecolor(BlendColor(wc, RGB(0, 0, 0), 0.5));
            line(iround(ma.x), iround(ma.y), iround(mb.x), iround(mb.y));
        }
    }
    if (mode == Mode2D::Gravity)
    {
        for (const auto& gw : gravWells)
        {
            Vec2 m = mini(gw.pos);
            setlinecolor(RGB(200, 50, 60));
            circle(iround(m.x), iround(m.y), 4);
            setfillcolor(RGB(200, 50, 60));
            solidcircle(iround(m.x), iround(m.y), 2);
        }
    }
    for (const auto& s : snakes)
    {
        if (!s.alive)
        {
            continue;
        }
        if (mode == Mode2D::Fog && !s.player)
        {
            continue;
        }
        Vec2 m = mini(s.body[0]);
        setfillcolor(s.skin.primary);
        solidcircle(iround(m.x), iround(m.y), s.player ? 4 : 2);
        if (s.player)
        {
            setlinecolor(RGB(255, 255, 255));
            circle(iround(m.x), iround(m.y), 5);
        }
    }
    Vec2 cMin = camera - Vec2(VIEW_W * 0.5, WINDOW_H * 0.5);
    Vec2 cMax = camera + Vec2(VIEW_W * 0.5, WINDOW_H * 0.5);
    Vec2 va = mini(Vec2(clampv(cMin.x, 0.0, worldW), clampv(cMin.y, 0.0, worldH)));
    Vec2 vb = mini(Vec2(clampv(cMax.x, 0.0, worldW), clampv(cMax.y, 0.0, worldH)));
    setlinecolor(RGB(130, 170, 225));
    rectangle(iround(va.x), iround(va.y), iround(vb.x), iround(vb.y));
}

void Battle2DScene::drawHUD() const
{
    const Snake2D* p = playerSnake();
    if (!p)
    {
        return;
    }
    int y = 10;
    HUD_Text(16, y, 22, RGB(235, 242, 255), L"存活 " + std::to_wstring(aliveCount()) + L"    排名 " + std::to_wstring(playerRank()) + L"    击杀 " + std::to_wstring(p->kills));
    y += 28;
    if (p->boosting)
    {
        HUD_Text(16, y, 19, RGB(255, 185, 82), L"▶ 冲刺中");
    }
    y += 24;
    if (mode == Mode2D::Storm)
    {
        if (stormPaused)
        {
            HUD_Text(16, y, 19, RGB(85, 195, 115), L"缩圈暂停  " + ToWStr(std::max(0.0, stormPhaseTimer), 0) + L"s 后缩圈");
        }
        else
        {
            HUD_Text(16, y, 19, RGB(220, 95, 80), L"正在缩圈  " + ToWStr(std::max(0.0, stormPhaseTimer), 0) + L"s");
        }
        y += 24;
    }
    if (mode == Mode2D::Fog)
    {
        HUD_Text(16, y, 18, RGB(140, 162, 195), L"视野 " + ToWStr(p->visionRadius, 0));
        y += 22;
        if (fogStormPaused)
        {
            HUD_Text(16, y, 18, RGB(85, 175, 105), L"缩圈暂停  " + ToWStr(std::max(0.0, fogStormPhaseTimer), 0) + L"s 后缩圈");
        }
        else
        {
            HUD_Text(16, y, 18, RGB(200, 85, 70), L"正在缩圈  " + ToWStr(std::max(0.0, fogStormPhaseTimer), 0) + L"s");
        }
        y += 22;
    }
    if (mode == Mode2D::Beacon)
    {
        COLORREF tc = beaconTimer > 30 ? RGB(240, 210, 90) : RGB(255, 95, 85);
        wchar_t buf[32];
        swprintf_s(buf, L"剩余 %d:%02d", (int)beaconTimer / 60, (int)beaconTimer % 60);
        HUD_Text(16, y, 22, tc, buf);
        y += 26;
    }
    std::vector<std::tuple<int, std::wstring, int, COLORREF>> entries;
    std::vector<int> order;
    for (int i = 0; i < isize(); ++i)
    {
        if (snakes[i].alive)
        {
            order.push_back(i);
        }
    }
    std::sort(order.begin(), order.end(), [this](int a, int b)
              {
                  return snakes[a].score > snakes[b].score;
              });
    int shown = 0;
    for (int i = 0; i < (int)order.size() && shown < 10; ++i)
    {
        const Snake2D& s = snakes[order[i]];
        std::wstring ln;
        if (s.player)
        {
            ln = L"▶ " + s.name;
        }
        else if (SnakeNames::IsSpecial(s.name))
        {
            ln = L"★ " + s.name;
        }
        else
        {
            ln = s.name;
        }
        if (mode == Mode2D::Fog && p && !s.player)
        {
            double distM = std::sqrt(DistSq(p->body[0], s.body[0])) / 100.0;
            ln += L"  " + ToWStr(distM, 1) + L"m";
        }
        entries.push_back({ shown + 1,ln,(int)s.score,s.player ? RGB(115,252,168) : s.skin.primary });
        ++shown;
    }
    HUD_Leaderboard(VIEW_W - 16, 10, entries);
    HUD_TextCenter(VIEW_W / 2, WINDOW_H - 30, 17, RGB(90, 110, 145), L"鼠标转向 · 左键冲刺");
}

void Battle2DScene::drawResult() const
{
    const Snake2D* p = playerSnake();
    std::vector<std::pair<std::wstring, std::wstring>> stats;
    stats.push_back({ L"模式",ModeName2D(mode) });
    stats.push_back({ L"结果",won ? L"胜利" : L"阵亡" });
    if (p)
    {
        stats.push_back({ L"排名",std::to_wstring(playerRank()) + L" / " + std::to_wstring(isize()) });
        stats.push_back({ L"击杀数",std::to_wstring(p->kills) });
        stats.push_back({ L"最终得分",std::to_wstring((int)p->score) });
        stats.push_back({ L"体长",std::to_wstring((int)p->body.size()) });
    }
    stats.push_back({ L"剩余蛇数",std::to_wstring(aliveCount()) + L" / " + std::to_wstring(isize()) });
    stats.push_back({ L"游戏用时",ToWStr(elapsed,1) + L" 秒" });
    if (mode == Mode2D::Storm)
    {
        stats.push_back({ L"缩圈阶段",std::to_wstring(stormPhase) });
    }
    if (mode == Mode2D::Beacon)
    {
        wchar_t buf[32];
        swprintf_s(buf, L"%d:%02d", (int)(180 - beaconTimer) / 60, (int)(180 - beaconTimer) % 60);
        stats.push_back({ L"战斗时长",buf });
    }
    if (mode == Mode2D::Fog)
    {
        stats.push_back({ L"缩圈阶段",std::to_wstring(fogStormPhase) });
        if (p)
        {
            stats.push_back({ L"最终视野",ToWStr(p->visionRadius,0) });
        }
    }
    RECT box = DrawResultScreen(won ? L"胜利" : L"阵亡", won ? RGB(115, 252, 168) : RGB(252, 125, 125), stats, L"", true);
    const_cast<Battle2DScene*>(this)->retryRc_ = MakeRect(box.left + 60, box.bottom - 58, 140, 44);
    const_cast<Battle2DScene*>(this)->menuRc_ = MakeRect(box.right - 200, box.bottom - 58, 140, 44);
}