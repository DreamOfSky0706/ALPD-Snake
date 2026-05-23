#include "App.h"
#include "Scenes.h"
#include <ctime>
#include <sys/timeb.h>

static double getTimeMs()
{
    timeb t;
    ftime(&t);
    return (double)t.time * 1000.0 + (double)t.millitm;
}

void App::init()
{
    save_.load();
    initgraph(WINDOW_W, WINDOW_H);
    setbkmode(TRANSPARENT);
    BeginBatchDraw();
    scene_ = CreateMenuScene();
    scene_->onEnter(*this);
    lastTime_ = getTimeMs() / 1000.0;
}

void App::run()
{
    while (running_)
    {
        double now = getTimeMs() / 1000.0;
        double dt = now - lastTime_;
        lastTime_ = now;
        if (dt > 0.1)
        {
            dt = 0.1;
        }
        if (dt < 0.001)
        {
            dt = 0.001;
        }
        input_.beginFrame();
        scene_->update(*this, dt);
        input_.endFrame();
        if (next_)
        {
            scene_->onExit(*this);
            scene_ = std::move(next_);
            scene_->onEnter(*this);
        }
        scene_->render(*this);
        FlushBatchDraw();
        Sleep(1);
    }
    EndBatchDraw();
    closegraph();
}

void App::openMenu()
{
    setScene(CreateMenuScene());
}

void App::openModeSelect(int d)
{
    setScene(CreateModeSelectScene(d));
}

void App::openSkinSelect()
{
    setScene(CreateSkinSelectScene());
}

void App::openRecords()
{
    setScene(CreateRecordsScene());
}

void App::openClassic(int d)
{
    setScene(CreateClassicScene(d));
}

void App::openBattle2D(Mode2D m)
{
    setScene(CreateBattle2DScene(m));
}

void App::openBattle3D(Mode3D m)
{
    setScene(CreateBattle3DScene(m));
}

void App::openPlayMode()
{
    setScene(CreatePlayModeScene());
}

void App::openLobby()
{
    setScene(CreateLobbyScene());
}

void App::openRoom(bool h)
{
    setScene(CreateRoomScene(h));
}

void App::openNetModeSelect(bool h)
{
    setScene(CreateNetModeSelectScene(h));
}

void App::openNetBattle2D(Mode2D m, bool h)
{
    setScene(CreateNetBattle2DScene(m, h));
}

void App::openNetBattle3D(Mode3D m, bool h)
{
    setScene(CreateNetBattle3DScene(m, h));
}

void App::openNetClassic(int d, bool h)
{
    setScene(CreateNetClassicScene(d, h));
}

void App::recordClassic(int diff, int score, bool won)
{
    save_.totalGames++;
    save_.classicPlays[diff]++;
    if (won)
    {
        save_.totalWins++;
        save_.classicWins[diff]++;
    }
    if (score > save_.classicHigh[diff])
    {
        save_.classicHigh[diff] = score;
    }
    save_.save();
}

void App::recordBattle2D(int kills, bool won)
{
    save_.plays2D++;
    save_.totalGames++;
    if (won)
    {
        save_.wins2D++;
        save_.totalWins++;
    }
    save_.totalKills += kills;
    if (kills > save_.bestKills2D)
    {
        save_.bestKills2D = kills;
    }
    save_.save();
}

void App::recordBattle3D(int kills, bool won)
{
    save_.plays3D++;
    save_.totalGames++;
    if (won)
    {
        save_.wins3D++;
        save_.totalWins++;
    }
    save_.totalKills += kills;
    if (kills > save_.bestKills3D)
    {
        save_.bestKills3D = kills;
    }
    save_.save();
}