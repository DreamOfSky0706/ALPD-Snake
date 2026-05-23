#include "B3DScene.h"
#include "HUD.h"
#include "Overlay.h"
#include "GameTypes.h"
#include "SnakeNames.h"

Battle3DScene::PortalView Battle3DScene::buildPortalView(const Vec3& ep, const Vec3& en)const
{
    PortalView pv;
    pv.eye = ep + en * 5.0;
    pv.fwd = en.normalized();
    Vec3 r = Cross(pv.fwd, wUp());
    if (r.lengthSq() < 1e-8)
    {
        r = Cross(pv.fwd, Vec3(1, 0, 0));
    }
    pv.right = r.normalized();
    pv.up = Cross(pv.right, pv.fwd).normalized();
    return pv;
}

Battle3DScene::Proj Battle3DScene::projectFrom(const Vec3& wp, const PortalView& pv, double prR)const
{
    Vec3 rel = wp - pv.eye;
    double cx = Dot(rel, pv.right);
    double cy = Dot(rel, pv.up);
    double cz = Dot(rel, pv.fwd);
    if (cz <= 5)
    {
        return{};
    }
    double focal = prR * 2.8;
    return{ true,cx * focal / cz,-cy * focal / cz,focal / cz,cz };
}

void Battle3DScene::drawPortalContent(int pcx, int pcy, int portalR, const Vec3& ep, const Vec3& en)const
{
    if (portalR < 8)
    {
        return;
    }
    PortalView pv = buildPortalView(ep, en);
    double prR = (double)portalR;
    auto inC = [&](double dx, double dy)
        {
            return dx * dx + dy * dy <= prR * prR * 0.95;
        };
    struct D
    {
        double depth;
        int sx;
        int sy;
        int r;
        COLORREF col;
        bool head;
    };
    std::vector<D> dots;
    for (const auto& f : foods)
    {
        Proj fp = projectFrom(f.pos, pv, prR);
        if (!fp.ok || !inC(fp.x, fp.y))
        {
            continue;
        }
        dots.push_back({ fp.depth,pcx + iround(fp.x),pcy + iround(fp.y),std::max(1,iround(f.radius * fp.scale * 0.6)),f.color,false });
    }
    for (const auto& sn : snakes)
    {
        if (!sn.alive)
        {
            continue;
        }
        int total = (int)sn.body.size();
        for (int i = 0; i < total; i += 2)
        {
            Proj sp = projectFrom(sn.body[i], pv, prR);
            if (!sp.ok || !inC(sp.x, sp.y))
            {
                continue;
            }
            double t = total <= 1 ? 0.0 : (double)i / (double)(total - 1);
            COLORREF col = SkinColor(sn.skin, i, total);
            col = BlendColor(col, RGB(18, 22, 32), t * 0.48);
            dots.push_back({ sp.depth,pcx + iround(sp.x),pcy + iround(sp.y),std::max(1,iround(sn.radius * (1.0 - t * 0.18) * sp.scale * 0.6)),col,i == 0 });
        }
    }
    if (mode == Mode3D::Rings)
    {
        for (const auto& rn : rings)
        {
            Proj rp = projectFrom(rn, pv, prR);
            if (!rp.ok || !inC(rp.x, rp.y))
            {
                continue;
            }
            dots.push_back({ rp.depth,pcx + iround(rp.x),pcy + iround(rp.y),std::max(3,iround(30 * rp.scale)),RGB(118,228,168),false });
        }
    }
    for (const auto& pp : portals)
    {
        for (int side = 0; side < 2; ++side)
        {
            Vec3 gp = (side == 0) ? pp.a : pp.b;
            Proj gproj = projectFrom(gp, pv, prR);
            if (!gproj.ok || !inC(gproj.x, gproj.y))
            {
                continue;
            }
            dots.push_back({ gproj.depth,pcx + iround(gproj.x),pcy + iround(gproj.y),std::max(3,iround(28 * gproj.scale)),PortalColor(pp.colorIdx),false });
        }
    }
    std::sort(dots.begin(), dots.end(), [](const D& a, const D& b)
              {
                  return a.depth > b.depth;
              });
    for (const auto& d : dots)
    {
        double dx = d.sx - pcx;
        double dy = d.sy - pcy;
        if (dx * dx + dy * dy > prR * prR)
        {
            continue;
        }
        double fog = clampv((d.depth - 100) / 1600.0, 0.0, 0.75);
        setfillcolor(BlendColor(d.col, RGB(8, 10, 18), fog));
        solidcircle(d.sx, d.sy, d.r);
        if (d.head)
        {
            setlinecolor(BlendColor(RGB(240, 240, 250), RGB(8, 10, 18), fog * 0.6));
            circle(d.sx, d.sy, d.r + 1);
        }
    }
}

void Battle3DScene::drawWorld()const
{
    setfillcolor(RGB(8, 12, 22));
    solidrectangle(0, 0, VIEW_W, WINDOW_H);
    for (int i = 0; i < 150; ++i)
    {
        int sx = (i * 137 + 23) % VIEW_W;
        int sy = (i * 281 + 47) % WINDOW_H;
        int br = 26 + (i * 17) % 24;
        setfillcolor(RGB(br, br + 3, br + 9));
        solidcircle(sx, sy, (i % 6 == 0) ? 1 : 0);
    }
    std::array<Vec3, 8> c = { Vec3(-boxX,-boxY,-boxZ),Vec3(boxX,-boxY,-boxZ),Vec3(boxX,boxY,-boxZ),Vec3(-boxX,boxY,-boxZ),Vec3(-boxX,-boxY,boxZ),Vec3(boxX,-boxY,boxZ),Vec3(boxX,boxY,boxZ),Vec3(-boxX,boxY,boxZ) };
    int edges[12][2] = { {0,1},{1,2},{2,3},{3,0},{4,5},{5,6},{6,7},{7,4},{0,4},{1,5},{2,6},{3,7} };
    setlinecolor(RGB(42, 68, 112));
    for (int i = 0; i < 12; ++i)
    {
        Proj a = project(c[edges[i][0]]);
        Proj b = project(c[edges[i][1]]);
        if (a.ok && b.ok)
        {
            line(iround(a.x), iround(a.y), iround(b.x), iround(b.y));
        }
    }
    if (mode == Mode3D::Rings)
    {
        setlinecolor(RGB(118, 228, 168));
        for (const auto& r : rings)
        {
            Proj p = project(r);
            if (!p.ok)
            {
                continue;
            }
            int rr = std::max(8, iround(65 * p.scale));
            circle(iround(p.x), iround(p.y), rr);
            circle(iround(p.x), iround(p.y), std::max(2, rr - 7));
        }
    }
    if (mode == Mode3D::Portal)
    {
        struct PD
        {
            int pi;
            int side;
            double depth;
        };
        std::vector<PD> pdraws;
        for (int pi = 0; pi < (int)portals.size(); ++pi)
        {
            const auto& pp = portals[pi];
            Proj pa = project(pp.a);
            if (pa.ok)
            {
                pdraws.push_back({ pi,0,pa.depth });
            }
            Proj pb = project(pp.b);
            if (pb.ok)
            {
                pdraws.push_back({ pi,1,pb.depth });
            }
        }
        std::sort(pdraws.begin(), pdraws.end(), [](const PD& a, const PD& b)
                  {
                      return a.depth > b.depth;
                  });
        for (const auto& pd : pdraws)
        {
            const auto& pp = portals[pd.pi];
            Vec3 gatePos = (pd.side == 0) ? pp.a : pp.b;
            Vec3 exitPos = (pd.side == 0) ? pp.b : pp.a;
            Vec3 exitNorm = (pd.side == 0) ? pp.bNorm : pp.aNorm;
            Proj gp = project(gatePos);
            if (!gp.ok)
            {
                continue;
            }
            int gcx = iround(gp.x);
            int gcy = iround(gp.y);
            int gr = std::max(16, iround(PORTAL_VIS_R * gp.scale));
            if (gcx<-gr - 10 || gcx>VIEW_W + gr + 10 || gcy<-gr - 10 || gcy>WINDOW_H + gr + 10)
            {
                continue;
            }
            COLORREF gateCol = PortalColor(pp.colorIdx);
            setfillcolor(RGB(6, 8, 14));
            solidcircle(gcx, gcy, gr);
            drawPortalContent(gcx, gcy, gr, exitPos, exitNorm);
            setlinecolor(gateCol);
            circle(gcx, gcy, gr);
            circle(gcx, gcy, gr + 3);
            circle(gcx, gcy, gr + 5);
            setlinecolor(BlendColor(gateCol, RGB(255, 255, 255), 0.30));
            circle(gcx, gcy, gr + 1);
            for (const auto& sn : snakes)
            {
                if (!sn.alive)
                {
                    continue;
                }
                for (size_t bi = 0; bi < sn.body.size(); bi += 4)
                {
                    if (DistSq(sn.body[bi], gatePos) < (sn.radius + PORTAL_TRIG_R + 20) * (sn.radius + PORTAL_TRIG_R + 20))
                    {
                        setlinecolor(RGB(255, 255, 200));
                        circle(gcx, gcy, gr + 9);
                        goto nextP;
                    }
                }
            }
        nextP:;
        }
    }
    struct Blob
    {
        double depth;
        int x;
        int y;
        int r;
        COLORREF color;
        bool head;
        bool ringB;
    };
    std::vector<Blob> blobs;
    for (const auto& f : foods)
    {
        Proj p = project(f.pos);
        if (!p.ok || p.x<-40 || p.x>VIEW_W + 40 || p.y<-40 || p.y>WINDOW_H + 40)
        {
            continue;
        }
        blobs.push_back({ p.depth,iround(p.x),iround(p.y),std::max(2,iround(f.radius * p.scale)),f.color,false,false });
    }
    for (const auto& s : snakes)
    {
        if (!s.alive)
        {
            continue;
        }
        int total = (int)s.body.size();
        for (size_t i = 0; i < s.body.size(); ++i)
        {
            if (firstPerson && s.player && i < 3)
            {
                continue;
            }
            Proj p = project(s.body[i]);
            if (!p.ok || p.x<-50 || p.x>VIEW_W + 50 || p.y<-50 || p.y>WINDOW_H + 50)
            {
                continue;
            }
            double t = total <= 1 ? 0.0 : (double)i / (double)(total - 1);
            COLORREF col = SkinColor(s.skin, (int)i, total);
            col = BlendColor(col, RGB(18, 22, 32), t * 0.48);
            blobs.push_back({ p.depth,iround(p.x),iround(p.y),std::max(2,iround((s.radius * (1 - t * 0.18)) * p.scale)),col,i == 0,s.ringBoostTimer > 0 && i == 0 });
        }
    }
    std::sort(blobs.begin(), blobs.end(), [](const Blob& a, const Blob& b)
              {
                  return a.depth > b.depth;
              });
    for (const auto& b : blobs)
    {
        double fog = clampv((b.depth - 160) / 1800.0, 0.0, 0.78);
        setfillcolor(BlendColor(b.color, RGB(10, 14, 24), fog));
        solidcircle(b.x, b.y, b.r);
        if (b.head)
        {
            setlinecolor(BlendColor(RGB(242, 242, 248), RGB(10, 14, 24), fog * 0.6));
            circle(b.x, b.y, b.r + 2);
            if (b.ringB)
            {
                setlinecolor(BlendColor(RGB(120, 240, 180), RGB(10, 14, 24), fog * 0.4));
                circle(b.x, b.y, b.r + 5);
                circle(b.x, b.y, b.r + 8);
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

void Battle3DScene::drawMiniMap()const
{
    int mw = 200;
    int mh = 160;
    int mx = VIEW_W - mw - 14;
    int my = WINDOW_H - mh - 14;
    HUD_Box(mx, my, mw, mh, RGB(8, 12, 18), 0.55);
    setlinecolor(RGB(42, 65, 105));
    rectangle(mx, my, mx + mw, my + mh);
    HUD_Text(mx + 6, my + 4, 15, RGB(160, 180, 210), L"俯视图");
    RECT map = MakeRect(mx + 6, my + 24, mw - 12, mh - 30);
    setfillcolor(RGB(12, 18, 26));
    solidrectangle(map.left, map.top, map.right, map.bottom);
    setlinecolor(RGB(50, 78, 118));
    rectangle(map.left, map.top, map.right, map.bottom);
    auto mini = [&](const Vec3& p)->Vec2
        {
            return Vec2(map.left + (p.x + boxX) / (boxX * 2) * (map.right - map.left), map.top + (p.z + boxZ) / (boxZ * 2) * (map.bottom - map.top));
        };
    for (const auto& f : foods)
    {
        if (!f.big)
        {
            continue;
        }
        Vec2 m = mini(f.pos);
        setfillcolor(RGB(255, 188, 60));
        solidcircle(iround(m.x), iround(m.y), 1);
    }
    if (mode == Mode3D::Rings)
    {
        for (const auto& r : rings)
        {
            Vec2 m = mini(r);
            setfillcolor(RGB(118, 228, 168));
            solidcircle(iround(m.x), iround(m.y), 3);
        }
    }
    if (mode == Mode3D::Portal)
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
    for (const auto& s : snakes)
    {
        if (!s.alive)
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
    if (const Snake3D* pl = playerSnake())
    {
        Vec2 m = mini(pl->body[0]);
        Vec2 d = Vec2(pl->dir.x, pl->dir.z).normalized() * 12;
        setlinecolor(RGB(255, 255, 255));
        line(iround(m.x), iround(m.y), iround(m.x + d.x), iround(m.y + d.y));
    }
}

void Battle3DScene::drawHUD()const
{
    const Snake3D* p = playerSnake();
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
    else if (p->ringBoostTimer > 0)
    {
        HUD_Text(16, y, 19, RGB(120, 240, 180), L"▶ 环门加速");
    }
    y += 24;
    HUD_Text(16, y, 17, RGB(110, 130, 168), firstPerson ? L"第一人称 [V切换]" : L"第三人称 [V切换]");
    y += 22;
    double remaining = std::max(0.0, 180.0 - elapsed);
    wchar_t tbuf[32];
    swprintf_s(tbuf, L"剩余 %d:%02d", (int)remaining / 60, (int)remaining % 60);
    COLORREF tc = remaining > 30 ? RGB(240, 210, 90) : RGB(255, 95, 85);
    HUD_Text(16, y, 22, tc, tbuf);
    y += 26;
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
        const Snake3D& s = snakes[order[i]];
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
        COLORREF col = s.player ? RGB(115, 252, 168) : s.skin.primary;
        entries.push_back({ shown + 1,ln,(int)s.score,col });
        ++shown;
    }
    HUD_Leaderboard(VIEW_W - 16, 10, entries);
    HUD_TextCenter(VIEW_W / 2, WINDOW_H - 30, 17, RGB(90, 110, 145), L"WASD移动 · 鼠标视角 · 左键冲刺 · V切换视角");
}

void Battle3DScene::drawResult() const
{
    const Snake3D* p = playerSnake();
    std::vector<std::pair<std::wstring, std::wstring>> stats;
    stats.push_back({ L"模式",L"3D · " + ModeName3D(mode) });
    stats.push_back({ L"结果",won ? L"胜利" : L"阵亡" });
    if (p)
    {
        stats.push_back({ L"排名",std::to_wstring(playerRank()) + L" / " + std::to_wstring(isize()) });
        stats.push_back({ L"击杀数",std::to_wstring(p->kills) });
        stats.push_back({ L"最终得分",std::to_wstring((int)p->score) });
        stats.push_back({ L"体长",std::to_wstring((int)p->body.size()) });
    }
    stats.push_back({ L"剩余蛇数",std::to_wstring(aliveCount()) + L" / " + std::to_wstring(isize()) });
    stats.push_back({ L"游戏用时",ToWStr(elapsed, 1) + L" 秒" });
    RECT box = DrawResultScreen(won ? L"胜利" : L"阵亡", won ? RGB(115, 252, 168) : RGB(252, 125, 125), stats, L"", true);
    const_cast<Battle3DScene*>(this)->retryRc_ = MakeRect(box.left + 60, box.bottom - 58, 140, 44);
    const_cast<Battle3DScene*>(this)->menuRc_ = MakeRect(box.right - 200, box.bottom - 58, 140, 44);
}