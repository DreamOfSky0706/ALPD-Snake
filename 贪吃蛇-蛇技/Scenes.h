#pragma once
#include "Scene.h"
#include "GameTypes.h"
#include <memory>

std::unique_ptr<Scene> CreateMenuScene();
std::unique_ptr<Scene> CreateClassicScene(int diff);
std::unique_ptr<Scene> CreateBattle2DScene(Mode2D mode);
std::unique_ptr<Scene> CreateBattle3DScene(Mode3D mode);
std::unique_ptr<Scene> CreateModeSelectScene(int dim);
std::unique_ptr<Scene> CreateSkinSelectScene();
std::unique_ptr<Scene> CreateRecordsScene();
std::unique_ptr<Scene> CreatePlayModeScene();
std::unique_ptr<Scene> CreateLobbyScene();
std::unique_ptr<Scene> CreateRoomScene(bool isHost);
std::unique_ptr<Scene> CreateNetModeSelectScene(bool isHost);
std::unique_ptr<Scene> CreateNetBattle2DScene(Mode2D mode, bool isHost);
std::unique_ptr<Scene> CreateNetBattle3DScene(Mode3D mode, bool isHost);
std::unique_ptr<Scene> CreateNetClassicScene(int diff, bool isHost);