#pragma once
#include "Common.h"
#include "Input.h"
#include "SaveData.h"
#include "Scene.h"
#include "GameTypes.h"
#include <memory>

class App
{
    std::unique_ptr<Scene> scene_, next_;
    Input input_;
    SaveData save_;
    bool running_{ true };
    double lastTime_{};
public:
    void init();
    void run();
    void quit()
    {
        running_ = false;
    }

    Input& input()
    {
        return input_;
    }

    SaveData& save()
    {
        return save_;
    }

    void setScene(std::unique_ptr<Scene> s)
    {
        next_ = std::move(s);
    }

    void openMenu();
    void openModeSelect(int dim);
    void openSkinSelect();
    void openRecords();
    void openClassic(int diff);
    void openBattle2D(Mode2D mode);
    void openBattle3D(Mode3D mode);

    void openPlayMode();
    void openLobby();
    void openRoom(bool isHost);
    void openNetModeSelect(bool isHost);
    void openNetBattle2D(Mode2D mode, bool isHost);
    void openNetBattle3D(Mode3D mode, bool isHost);
    void openNetClassic(int diff, bool isHost);

    void recordClassic(int diff, int score, bool won);
    void recordBattle2D(int kills, bool won);
    void recordBattle3D(int kills, bool won);
};