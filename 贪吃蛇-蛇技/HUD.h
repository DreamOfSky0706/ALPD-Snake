#pragma once
#include "Common.h"
#include "MathUtils.h"
#include <tuple>

void HUD_Text(int x, int y, int size, COLORREF c, const std::wstring& t);
void HUD_TextRight(int rx, int y, int size, COLORREF c, const std::wstring& t);
void HUD_TextCenter(int cx, int y, int size, COLORREF c, const std::wstring& t);
void HUD_Box(int x, int y, int w, int h, COLORREF bg, double alpha = 0.6);
void HUD_Leaderboard(int rx, int ty, const std::vector<std::tuple<int, std::wstring, int, COLORREF>>& entries);