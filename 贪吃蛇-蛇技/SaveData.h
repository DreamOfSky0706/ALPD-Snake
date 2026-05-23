#pragma once
#include <string>

struct SaveData
{
    int classicHigh[3]{};
    int classicPlays[3]{};
    int classicWins[3]{};
    int plays2D{};
    int wins2D{};
    int bestKills2D{};
    int plays3D{};
    int wins3D{};
    int bestKills3D{};
    int totalGames{};
    int totalWins{};
    int totalKills{};
    int skinIndex{};
    int skinPattern{};
    int skinPrimary{ 3 };
    int skinSecondary{ 10 };

    void load();
    void save() const;
};