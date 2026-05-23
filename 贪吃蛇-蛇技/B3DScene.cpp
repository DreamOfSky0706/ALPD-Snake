#include "B3DScene.h"
#include "App.h"
#include "Overlay.h"
#include "Countdown.h"
#include "DrawCore.h"

Battle3DScene::Battle3DScene(Mode3D m) :mode(m)
{
    initGame();
}

void Battle3DScene::onEnter(App& app)
{
    app.input().setRelativeMode(true);
    mouseReleased_ = false;
    paused_ = false;
    needRecapture_ = false;
    Snake3D* p = playerSnake();
    if (p)
    {
        p->skin = BuildSkin(app.save().skinPattern, app.save().skinPrimary, app.save().skinSecondary);
    }
}

void Battle3DScene::onExit(App& app)
{
    app.input().setRelativeMode(false);
}

void Battle3DScene::update(App& app, double dt)
{
    if (countdown_.isActive())
    {
        countdown_.update(dt);
        return;
    }
    if (needRecapture_)
    {
        app.input().setRelativeMode(true);
        mouseReleased_ = false;
        needRecapture_ = false;
    }
    if (done && !mouseReleased_)
    {
        app.input().setRelativeMode(false);
        mouseReleased_ = true;
    }
    if (done && resultInited_)
    {
        Vec2 mp = app.input().mousePos();
        if (app.input().leftPressed())
        {
            if (PtInRect2(retryRc_, mp))
            {
                app.openBattle3D(mode);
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
            app.input().setRelativeMode(false);
            return;
        }
        if (paused_)
        {
            paused_ = false;
            needRecapture_ = true;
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
                needRecapture_ = true;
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
    if (app.input().pressed('V'))
    {
        firstPerson = !firstPerson;
    }
    if (!done)
    {
        updateCamLook(app);
    }
    if (!done)
    {
        elapsed += dt;
        maintainFoods();
        if (elapsed >= reinforceTimer && aliveCount() < 10)
        {
            spawnReinf();
            reinforceTimer = elapsed + RandRange(26, 42);
        }
        Snake3D* p = playerSnake();
        if (p && p->alive)
        {
            updatePlayer(app, *p, dt);
        }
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
            updateCamPlace(*p, dt);
        }
        if (!done && elapsed >= timeLimit)
        {
            done = true;
            int bi = -1;
            double bs = -1;
            for (int i = 0; i < isize(); ++i)
            {
                if (snakes[i].alive && snakes[i].score > bs)
                {
                    bs = snakes[i].score;
                    bi = i;
                }
            }
            if (p && p->alive && bi >= 0 && snakes[bi].player)
            {
                won = true;
                msg = L"时间到，你的总分最高";
            }
            else
            {
                won = false;
                msg = L"时间到";
                if (bi >= 0)
                {
                    msg += L"，胜者: " + snakes[bi].name;
                }
            }
        }
        if (!done && (!p || !p->alive))
        {
            done = true;
            won = false;
            msg = L"被击败了";
        }
    }
    else
    {
        Snake3D* p = playerSnake();
        if (p)
        {
            updateCamPlace(*p, dt);
        }
    }
    if (done && !committed)
    {
        const Snake3D* p = playerSnake();
        app.recordBattle3D(p ? p->kills : 0, won);
        committed = true;
    }
}

void Battle3DScene::render(App& app)
{
    (void)app;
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
        setfillcolor(RGB(4, 6, 12));
        solidrectangle(0, 0, VIEW_W, WINDOW_H);
        drawWorld();
        drawMiniMap();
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
        const Snake3D* p = playerSnake();
        std::wstring info = L"用时 " + ToWStr(elapsed, 1) + L" 秒  存活 " + std::to_wstring(aliveCount());
        if (p)
        {
            info += L"  击杀 " + std::to_wstring(p->kills);
        }
        DrawCenteredX(VIEW_W / 2, by + 210, 16, RGB(90, 110, 145), info.c_str());
    }
    countdown_.draw();
}

int Battle3DScene::isize() const
{
    return(int)snakes.size();
}

Vec3 Battle3DScene::wUp() const
{
    return{ 0,1,0 };
}

Vec3 Battle3DScene::randPos(double m) const
{
    return{ RandRange(-boxX + m,boxX - m),RandRange(-boxY + m,boxY - m),RandRange(-boxZ + m,boxZ - m) };
}

Snake3D* Battle3DScene::playerSnake()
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

const Snake3D* Battle3DScene::playerSnake() const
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

int Battle3DScene::aliveCount() const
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

int Battle3DScene::playerRank() const
{
    const Snake3D* p = playerSnake();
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

std::unique_ptr<Scene> CreateBattle3DScene(Mode3D mode)
{
    return std::make_unique<Battle3DScene>(mode);
}
