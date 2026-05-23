#include "ClassicScene.h"
#include "App.h"
#include "DrawCore.h"
#include "HUD.h"
#include "Overlay.h"

ClassicScene::ClassicScene(int d) :diff(d)
{
    initGame();
}

void ClassicScene::onEnter(App& app)
{
    app.input().setRelativeMode(false);
    paused_ = false;
    skin = BuildSkin(app.save().skinPattern, app.save().skinPrimary, app.save().skinSecondary);
}

void ClassicScene::initGame()
{
    offX = (WINDOW_W - cols * cellSize) / 2;
    offY = (WINDOW_H - rows * cellSize) / 2;
    walls.clear();
    foods.clear();
    if (diff == 0)
    {
        target = 45;
        moveInterval = 0.15;
        lives = 3;
        batchMin = 3;
        batchMax = 5;
        deadBecomesWall = false;
    }
    else if (diff == 1)
    {
        target = 35;
        moveInterval = 0.11;
        lives = 3;
        batchMin = 2;
        batchMax = 4;
        deadBecomesWall = true;
    }
    else
    {
        target = 40;
        moveInterval = 0.095;
        lives = 1;
        batchMin = 2;
        batchMax = 4;
        deadBecomesWall = false;
    }
    body.clear();
    dir = { 1,0 };
    nextDir = { 1,0 };
    score = 0;
    gameOver = false;
    won = false;
    committed = false;
    elapsed = 0;
    moveTimer = 0;
    invincibleTimer = 0;
    int sx = cols / 2;
    int sy = rows / 2;
    for (int i = 0; i < 5; ++i)
    {
        body.push_back(Vec2(sx - i, sy));
    }
    placeFoodBatch();
    resultInited = false;
    paused_ = false;
}

bool ClassicScene::isFree(int gx, int gy)const
{
    if (gx < 0 || gx >= cols || gy < 0 || gy >= rows)
    {
        return false;
    }
    for (const auto& w : walls)
    {
        if (iround(w.x) == gx && iround(w.y) == gy)
        {
            return false;
        }
    }
    for (const auto& b : body)
    {
        if (iround(b.x) == gx && iround(b.y) == gy)
        {
            return false;
        }
    }
    for (const auto& f : foods)
    {
        if (iround(f.x) == gx && iround(f.y) == gy)
        {
            return false;
        }
    }
    return true;
}

bool ClassicScene::isWall(int gx, int gy)const
{
    for (const auto& w : walls)
    {
        if (iround(w.x) == gx && iround(w.y) == gy)
        {
            return true;
        }
    }
    return false;
}

void ClassicScene::placeFoodBatch()
{
    int count = RandInt(batchMin, batchMax);
    foods.clear();
    for (int c = 0; c < count; ++c)
    {
        for (int att = 0; att < 3000; ++att)
        {
            int fx = RandInt(0, cols - 1);
            int fy = RandInt(0, rows - 1);
            if (isFree(fx, fy) && isSafeFoodPos(fx, fy))
            {
                foods.push_back(Vec2(fx, fy));
                break;
            }
        }
    }
    if (foods.empty())
    {
        for (int att = 0; att < 5000; ++att)
        {
            int fx = RandInt(0, cols - 1);
            int fy = RandInt(0, rows - 1);
            if (isFree(fx, fy))
            {
                foods.push_back(Vec2(fx, fy));
                return;
            }
        }
    }
}

void ClassicScene::resetSnake()
{
    body.clear();
    for (int att = 0; att < 3000; ++att)
    {
        int sx = RandInt(4, cols - 5);
        int sy = RandInt(4, rows - 5);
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
            body.push_back(Vec2(sx - i, sy));
        }
        dir = { 1,0 };
        nextDir = { 1,0 };
        moveTimer = 0;
        invincibleTimer = INVINCIBLE_DUR;
        return;
    }
    for (int i = 0; i < 5; ++i)
    {
        body.push_back(Vec2(cols / 2 - i, rows / 2));
    }
    dir = { 1,0 };
    nextDir = { 1,0 };
    moveTimer = 0;
    invincibleTimer = INVINCIBLE_DUR;
}

void ClassicScene::update(App& app, double dt)
{
    if (countdown_.isActive())
    {
        countdown_.update(dt);
        return;
    }
    if (gameOver && resultInited)
    {
        Vec2 mp = app.input().mousePos();
        if (app.input().leftPressed())
        {
            if (PtInRect2(retryRc, mp))
            {
                app.openClassic(diff);
                return;
            }
            if (PtInRect2(menuRc, mp))
            {
                app.openMenu();
                return;
            }
        }
        return;
    }
    if (app.input().pressed(VK_ESCAPE))
    {
        if (!gameOver && !paused_)
        {
            paused_ = true;
            return;
        }
        if (paused_)
        {
            paused_ = false;
            countdown_ = Countdown();
            return;
        }
    }
    if (paused_)
    {
        Vec2 mp = app.input().mousePos();
        if (app.input().leftPressed())
        {
            if (PtInRect2(pauseContinueRc_, mp))
            {
                paused_ = false;
                countdown_ = Countdown();
                return;
            }
            if (PtInRect2(pauseReturnRc_, mp))
            {
                app.openMenu();
                return;
            }
        }
        return;
    }
    if (gameOver)
    {
        return;
    }
    elapsed += dt;
    if (app.input().pressed(VK_UP) && dir.y == 0)
    {
        nextDir = { 0,-1 };
    }
    if (app.input().pressed(VK_DOWN) && dir.y == 0)
    {
        nextDir = { 0,1 };
    }
    if (app.input().pressed(VK_LEFT) && dir.x == 0)
    {
        nextDir = { -1,0 };
    }
    if (app.input().pressed(VK_RIGHT) && dir.x == 0)
    {
        nextDir = { 1,0 };
    }
    if (invincibleTimer > 0)
    {
        invincibleTimer -= dt;
    }
    moveTimer += dt;
    if (moveTimer < moveInterval)
    {
        return;
    }
    moveTimer -= moveInterval;
    dir = nextDir;
    Vec2 nh = body[0] + dir;
    int nx = iround(nh.x);
    int ny = iround(nh.y);
    if (invincibleTimer > 0)
    {
        if (nx < 0)
        {
            nx = cols - 1;
        }
        if (nx >= cols)
        {
            nx = 0;
        }
        if (ny < 0)
        {
            ny = rows - 1;
        }
        if (ny >= rows)
        {
            ny = 0;
        }
        nh = Vec2(nx, ny);
        if (isWall(nx, ny))
        {
            body.insert(body.begin(), nh);
            body.pop_back();
            return;
        }
    }
    else
    {
        bool hitWall = (nx < 0 || nx >= cols || ny < 0 || ny >= rows || isWall(nx, ny));
        bool hitBody = false;
        for (const auto& b : body)
        {
            if (iround(b.x) == nx && iround(b.y) == ny)
            {
                hitBody = true;
                break;
            }
        }
        if (hitWall || hitBody)
        {
            if (deadBecomesWall)
            {
                for (const auto& b : body)
                {
                    walls.push_back(b);
                }
            }
            else
            {
                for (const auto& b : body)
                {
                    foods.push_back(b);
                }
            }
            lives--;
            if (lives <= 0)
            {
                gameOver = true;
                won = false;
            }
            else
            {
                resetSnake();
                if (deadBecomesWall)
                {
                    validateFoods();
                }
            }
            return;
        }
    }
    body.insert(body.begin(), nh);
    bool ate = false;
    for (int fi = (int)foods.size() - 1; fi >= 0; --fi)
    {
        if (iround(foods[fi].x) == nx && iround(foods[fi].y) == ny)
        {
            score++;
            foods.erase(foods.begin() + fi);
            ate = true;
            break;
        }
    }
    if (!ate)
    {
        body.pop_back();
    }
    if (foods.empty())
    {
        placeFoodBatch();
    }
    if (score >= target)
    {
        gameOver = true;
        won = true;
    }
    if (gameOver && !committed)
    {
        app.recordClassic(diff, score, won);
        committed = true;
    }
}

void ClassicScene::render(App& app)
{
    setfillcolor(RGB(11, 16, 24));
    solidrectangle(0, 0, WINDOW_W, WINDOW_H);
    drawGrid();
    for (const auto& w : walls)
    {
        int px = offX + iround(w.x) * cellSize;
        int py = offY + iround(w.y) * cellSize;
        setfillcolor(RGB(48, 36, 36));
        solidrectangle(px + 1, py + 1, px + cellSize - 1, py + cellSize - 1);
    }
    for (const auto& f : foods)
    {
        int fx = offX + iround(f.x) * cellSize;
        int fy = offY + iround(f.y) * cellSize;
        setfillcolor(RGB(200, 160, 50));
        solidrectangle(fx + 3, fy + 3, fx + cellSize - 3, fy + cellSize - 3);
    }
    {
        int total = (int)body.size();
        bool blink = invincibleTimer > 0 && ((int)(elapsed * 6) % 2 == 0);
        for (int i = total - 1; i >= 0; --i)
        {
            COLORREF col = SkinColor(skin, i, total);
            if (blink)
            {
                col = BlendColor(col, RGB(255, 255, 255), 0.5);
            }
            setfillcolor(col);
            int px = offX + iround(body[i].x) * cellSize;
            int py = offY + iround(body[i].y) * cellSize;
            solidrectangle(px + 1, py + 1, px + cellSize - 1, py + cellSize - 1);
            if (i == 0)
            {
                setlinecolor(RGB(240, 244, 255));
                rectangle(px, py, px + cellSize, py + cellSize);
            }
        }
    }
    {
        const wchar_t* dnames[] = { L"简单",L"普通",L"困难" };
        int hudX = 16;
        int hudY = 12;
        wchar_t tbuf[64];
        {
            int mins = (int)elapsed / 60;
            int secs = (int)elapsed % 60;
            wchar_t timeBuf[16];
            swprintf_s(timeBuf, L"%02d:%02d", mins, secs);
            HUD_TextCenter(WINDOW_W / 2, 10, 24, RGB(200, 215, 240), timeBuf);
        }
        HUD_Text(hudX, hudY, 18, RGB(140, 160, 195), dnames[diff]);
        hudY += 26;
        int barW = 220;
        int barH = 24;
        double progress = clampv((double)score / (double)(target > 0 ? target : 1), 0.0, 1.0);
        int fillW = (int)(barW * progress);
        setfillcolor(RGB(24, 32, 48));
        solidrectangle(hudX, hudY, hudX + barW, hudY + barH);
        COLORREF barCol;
        if (progress >= 1.0)
        {
            barCol = RGB(115, 252, 168);
        }
        else if (progress >= 0.7)
        {
            barCol = RGB(72, 210, 130);
        }
        else if (progress >= 0.4)
        {
            barCol = RGB(72, 180, 220);
        }
        else
        {
            barCol = RGB(72, 140, 220);
        }
        if (fillW > 0)
        {
            setfillcolor(barCol);
            solidrectangle(hudX, hudY, hudX + fillW, hudY + barH);
        }
        setlinecolor(RGB(55, 78, 115));
        rectangle(hudX, hudY, hudX + barW, hudY + barH);
        if (fillW > 4)
        {
            setlinecolor(BlendColor(barCol, RGB(255, 255, 255), 0.35));
            line(hudX + 2, hudY + 2, hudX + fillW - 2, hudY + 2);
        }
        wchar_t scoreBuf[32];
        swprintf_s(scoreBuf, L"%d / %d", score, target);
        settextstyle(17, 0, L"Microsoft YaHei");
        int tw = textwidth(scoreBuf);
        int tx = hudX + (barW - tw) / 2;
        int ty2 = hudY + 3;
        settextcolor(RGB(0, 0, 0));
        outtextxy(tx + 1, ty2 + 1, scoreBuf);
        settextcolor(RGB(240, 245, 255));
        outtextxy(tx, ty2, scoreBuf);
        hudY += barH + 8;
        int maxLives = (diff == 2) ? 1 : 3;
        settextstyle(18, 0, L"Microsoft YaHei");
        settextcolor(RGB(140, 160, 195));
        outtextxy(hudX, hudY, L"生命  ");
        int heartX = hudX + textwidth(L"生命  ");
        settextstyle(22, 0, L"Microsoft YaHei");
        for (int i = 0; i < maxLives; ++i)
        {
            const wchar_t* ch = (i < lives) ? L"♥" : L"♡";
            settextcolor((i < lives) ? RGB(255, 72, 72) : RGB(80, 50, 50));
            outtextxy(heartX + i * 28, hudY - 2, ch);
        }
        hudY += 28;
        if (invincibleTimer > 0)
        {
            HUD_Text(hudX, hudY, 17, RGB(255, 220, 80), L"★ 无敌保护中");
        }
    }
    if (gameOver)
    {
        const wchar_t* dnames[] = { L"简单",L"普通",L"困难" };
        wchar_t modeBuf[64];
        swprintf_s(modeBuf, L"经典·%s", dnames[diff]);
        wchar_t scoreBuf[32];
        swprintf_s(scoreBuf, L"%d/%d", score, target);
        wchar_t timeBuf[32];
        swprintf_s(timeBuf, L"%.1f 秒", elapsed);
        std::vector<std::pair<std::wstring, std::wstring>> stats;
        stats.push_back({ L"模式",modeBuf });
        stats.push_back({ L"结果",won ? L"胜利" : L"失败" });
        stats.push_back({ L"得分",scoreBuf });
        stats.push_back({ L"体长",std::to_wstring((int)body.size()) });
        stats.push_back({ L"游戏用时",timeBuf });
        RECT box = DrawResultScreen(won ? L"胜利" : L"失败", won ? RGB(115, 252, 168) : RGB(252, 125, 125), stats, L"", true);
        retryRc = MakeRect(box.left + 60, box.bottom - 58, 140, 44);
        menuRc = MakeRect(box.right - 200, box.bottom - 58, 140, 44);
        resultInited = true;
        Vec2 mp = app.input().mousePos();
        DrawBtn(retryRc, L"重来", PtInRect2(retryRc, mp), RGB(72, 195, 130), 22);
        DrawBtn(menuRc, L"返回", PtInRect2(menuRc, mp), RGB(160, 80, 80), 22);
    }
    if (paused_)
    {
        for (int i = 0; i < 4; ++i)
        {
            setfillcolor(RGB(2, 3, 8));
            solidrectangle(0, 0, WINDOW_W, WINDOW_H);
        }
        int bw = 420;
        int bh = 260;
        int bx = (WINDOW_W - bw) / 2;
        int by = (WINDOW_H - bh) / 2;
        setfillcolor(RGB(14, 20, 34));
        solidrectangle(bx, by, bx + bw, by + bh);
        setlinecolor(RGB(55, 80, 125));
        rectangle(bx, by, bx + bw, by + bh);
        setlinecolor(RGB(90, 165, 255));
        line(bx + 1, by, bx + bw - 1, by);
        DrawCenteredX(WINDOW_W / 2, by + 30, 40, RGB(235, 242, 255), L"游戏暂停");
        DrawCenteredX(WINDOW_W / 2, by + 80, 18, RGB(120, 145, 180), L"按 ESC 继续游戏");
        pauseContinueRc_ = MakeRect(bx + 40, by + 130, 150, 48);
        pauseReturnRc_ = MakeRect(bx + bw - 190, by + 130, 150, 48);
        Vec2 mp = app.input().mousePos();
        DrawBtn(pauseContinueRc_, L"继续游戏", PtInRect2(pauseContinueRc_, mp), RGB(72, 195, 130), 22);
        DrawBtn(pauseReturnRc_, L"返回主界面", PtInRect2(pauseReturnRc_, mp), RGB(180, 80, 80), 22);
        wchar_t piBuf[64];
        swprintf_s(piBuf, L"用时 %.1f 秒  得分 %d/%d", elapsed, score, target);
        DrawCenteredX(WINDOW_W / 2, by + 210, 16, RGB(90, 110, 145), piBuf);
    }
    countdown_.draw();
}

void ClassicScene::drawGrid()const
{
    setlinecolor(RGB(16, 22, 34));
    for (int x = 0; x <= cols; ++x)
    {
        line(offX + x * cellSize, offY, offX + x * cellSize, offY + rows * cellSize);
    }
    for (int y = 0; y <= rows; ++y)
    {
        line(offX, offY + y * cellSize, offX + cols * cellSize, offY + y * cellSize);
    }
    setlinecolor(RGB(50, 65, 95));
    rectangle(offX - 1, offY - 1, offX + cols * cellSize + 1, offY + rows * cellSize + 1);
}

bool ClassicScene::isSafeFoodPos(int fx, int fy) const
{
    if (diff != 1)
    {
        return true;
    }
    if (fx < 0 || fx >= cols || fy < 0 || fy >= rows)
    {
        return false;
    }
    if (isWall(fx, fy))
    {
        return false;
    }
    const int dx[] = { 0, 0, 1, -1 };
    const int dy[] = { 1, -1, 0, 0 };
    int freeNb = 0;
    for (int d = 0; d < 4; ++d)
    {
        int nx = fx + dx[d];
        int ny = fy + dy[d];
        if (nx >= 0 && nx < cols && ny >= 0 && ny < rows && !isWall(nx, ny))
        {
            freeNb++;
        }
    }
    if (freeNb <= 1)
    {
        return false;
    }
    int need = (int)body.size() + 4;
    if (need < 10)
    {
        need = 10;
    }
    std::vector<bool> vis(cols * rows, false);
    std::vector<std::pair<int, int>> q;
    q.reserve(need + 8);
    q.push_back({ fx, fy });
    vis[fy * cols + fx] = true;
    int head = 0;
    int count = 0;
    while (head < (int)q.size())
    {
        auto [cx, cy] = q[head++];
        count++;
        if (count >= need)
        {
            return true;
        }
        for (int d = 0; d < 4; ++d)
        {
            int nx = cx + dx[d];
            int ny = cy + dy[d];
            if (nx >= 0 && nx < cols && ny >= 0 && ny < rows && !vis[ny * cols + nx] && !isWall(nx, ny))
            {
                vis[ny * cols + nx] = true;
                q.push_back({ nx, ny });
            }
        }
    }
    return false;
}

void ClassicScene::validateFoods()
{
    if (diff != 1)
    {
        return;
    }
    for (int i = 0; i < (int)foods.size(); ++i)
    {
        int fx = iround(foods[i].x);
        int fy = iround(foods[i].y);
        if (isWall(fx, fy) || !isSafeFoodPos(fx, fy))
        {
            bool relocated = false;
            for (int att = 0; att < 3000; ++att)
            {
                int nx = RandInt(0, cols - 1);
                int ny = RandInt(0, rows - 1);
                if (isWall(nx, ny))
                {
                    continue;
                }
                if (!isSafeFoodPos(nx, ny))
                {
                    continue;
                }
                bool ok = true;
                for (const auto& b : body)
                {
                    if (iround(b.x) == nx && iround(b.y) == ny)
                    {
                        ok = false;
                        break;
                    }
                }
                if (ok)
                {
                    for (int j = 0; j < (int)foods.size(); ++j)
                    {
                        if (j != i && iround(foods[j].x) == nx && iround(foods[j].y) == ny)
                        {
                            ok = false;
                            break;
                        }
                    }
                }
                if (ok)
                {
                    foods[i] = Vec2(nx, ny);
                    relocated = true;
                    break;
                }
            }
            if (!relocated)
            {
                foods.erase(foods.begin() + i);
                --i;
            }
        }
    }
}

std::unique_ptr<Scene> CreateClassicScene(int diff)
{
    return std::make_unique<ClassicScene>(diff);
}
