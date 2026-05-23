#include "B2DScene.h"
#include "App.h"
#include "Overlay.h"
#include "Countdown.h"
#include "DrawCore.h"

Battle2DScene::Battle2DScene(Mode2D m) :mode(m)
{
    initGame();
}

void Battle2DScene::onEnter(App& app)
{
    app.input().setRelativeMode(false);
    paused_ = false;
    Snake2D* p = playerSnake();
    if (p)
    {
        p->skin = BuildSkin(app.save().skinPattern, app.save().skinPrimary, app.save().skinSecondary);
    }
}

void Battle2DScene::onExit(App& app)
{
    app.input().setRelativeMode(false);
}

void Battle2DScene::update(App& app, double dt)
{
    if (countdown_.isActive())
    {
        countdown_.update(dt);
        return;
    }
    if (done && resultInited_)
    {
        Vec2 mp = app.input().mousePos();
        if (app.input().leftPressed())
        {
            if (PtInRect2(retryRc_, mp))
            {
                app.openBattle2D(mode);
                return;
            }
            if (PtInRect2(menuRc_, mp))
            {
                app.openMenu();
                return;
            }
        }
        return;
    }
    if (app.input().pressed(VK_ESCAPE))
    {
        if (!done && !paused_)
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
    if (!done)
    {
        elapsed += dt;
        maintainFoods();
        if (elapsed >= reinforceTimer && aliveCount() < 14)
        {
            spawnReinf();
            reinforceTimer = elapsed + RandRange(20, 34);
        }
        Snake2D* p = playerSnake();
        if (p && p->alive)
        {
            updatePlayer(app, *p, dt);
        }
        updateAlliances(dt);
        for (int i = 0; i < isize(); ++i)
        {
            if (snakes[i].alive && !snakes[i].player)
            {
                updateAI(i, dt);
            }
        }
        for (auto& s : snakes)
        {
            if (s.alive)
            {
                moveSnake(s, dt);
            }
        }
        applyMode(dt);
        consumeFoods();
        handleCollisions();
        p = playerSnake();
        if (p)
        {
            camera = Lerp(camera, p->body[0], ApproachFactor(6.0, dt));
        }
        if (mode != Mode2D::Beacon)
        {
            if (!p || !p->alive)
            {
                done = true;
                won = false;
                msg = L"被击败了";
            }
            if (!done && aliveCount() == 1 && p && p->alive)
            {
                done = true;
                won = true;
                msg = L"最后的幸存者";
            }
        }
        else
        {
            if (!p || !p->alive)
            {
                done = true;
                won = false;
                msg = L"被击败了";
            }
        }
    }
    if (done && !committed)
    {
        const Snake2D* p = playerSnake();
        app.recordBattle2D(p ? p->kills : 0, won);
        committed = true;
    }
}

void Battle2DScene::render(App& app)
{
    drawWorld();
    drawMiniMap();
    drawHUD();
    if (done)
    {
        drawResult();
        resultInited_ = true;
        Vec2 mp = app.input().mousePos();
        DrawBtn(retryRc_, L"重来", PtInRect2(retryRc_, mp), RGB(72, 195, 130), 22);
        DrawBtn(menuRc_, L"返回", PtInRect2(menuRc_, mp), RGB(160, 80, 80), 22);
    }
    if (paused_)
    {
        for (int i = 0; i < 4; ++i)
        {
            setfillcolor(RGB(2, 3, 8));
            solidrectangle(0, 0, VIEW_W, WINDOW_H);
        }
        int bw = 420;
        int bh = 260;
        int bx = (VIEW_W - bw) / 2;
        int by = (WINDOW_H - bh) / 2;
        setfillcolor(RGB(14, 20, 34));
        solidrectangle(bx, by, bx + bw, by + bh);
        setlinecolor(RGB(55, 80, 125));
        rectangle(bx, by, bx + bw, by + bh);
        setlinecolor(RGB(90, 165, 255));
        line(bx + 1, by, bx + bw - 1, by);
        DrawCenteredX(VIEW_W / 2, by + 30, 40, RGB(235, 242, 255), L"游戏暂停");
        DrawCenteredX(VIEW_W / 2, by + 80, 18, RGB(120, 145, 180), L"按 ESC 继续游戏");
        pauseContinueRc_ = MakeRect(bx + 40, by + 130, 150, 48);
        pauseReturnRc_ = MakeRect(bx + bw - 190, by + 130, 150, 48);
        Vec2 mp = app.input().mousePos();
        DrawBtn(pauseContinueRc_, L"继续游戏", PtInRect2(pauseContinueRc_, mp), RGB(72, 195, 130), 22);
        DrawBtn(pauseReturnRc_, L"返回主界面", PtInRect2(pauseReturnRc_, mp), RGB(180, 80, 80), 22);
        const Snake2D* p = playerSnake();
        std::wstring info = L"用时 " + ToWStr(elapsed, 1) + L" 秒  存活 " + std::to_wstring(aliveCount());
        if (p)
        {
            info += L"  击杀 " + std::to_wstring(p->kills);
        }
        DrawCenteredX(VIEW_W / 2, by + 210, 16, RGB(90, 110, 145), info.c_str());
    }
    countdown_.draw();
}

int Battle2DScene::isize() const
{
    return(int)snakes.size();
}

Vec2 Battle2DScene::wCenter() const
{
    return Vec2(worldW * 0.5, worldH * 0.5);
}

Vec2 Battle2DScene::randPos(double m) const
{
    return Vec2(RandRange(m, worldW - m), RandRange(m, worldH - m));
}

Vec2 Battle2DScene::toScr(const Vec2& p) const
{
    return Vec2(p.x - camera.x + VIEW_W * 0.5, p.y - camera.y + WINDOW_H * 0.5);
}

bool Battle2DScene::onScr(const Vec2& p, double m) const
{
    return p.x >= -m && p.x <= VIEW_W + m && p.y >= -m && p.y <= WINDOW_H + m;
}

Snake2D* Battle2DScene::playerSnake()
{
    for (auto& s : snakes)
    {
        if (s.player)
        {
            return &s;
        }
    }
    return nullptr;
}

const Snake2D* Battle2DScene::playerSnake() const
{
    for (const auto& s : snakes)
    {
        if (s.player)
        {
            return &s;
        }
    }
    return nullptr;
}

int Battle2DScene::aliveCount() const
{
    int c = 0;
    for (const auto& s : snakes)
    {
        if (s.alive)
        {
            ++c;
        }
    }
    return c;
}

int Battle2DScene::playerRank() const
{
    const Snake2D* p = playerSnake();
    if (!p)
    {
        return 0;
    }
    int r = 1;
    for (const auto& s : snakes)
    {
        if (s.alive && (&s != p) && s.score > p->score)
        {
            ++r;
        }
    }
    return r;
}

std::unique_ptr<Scene> CreateBattle2DScene(Mode2D mode)
{
    return std::make_unique<Battle2DScene>(mode);
}
