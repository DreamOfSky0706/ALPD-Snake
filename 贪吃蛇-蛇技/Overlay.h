#pragma once
#include "Common.h"
#include <string>
#include <vector>

void DrawOverlay(const std::wstring& title, const std::wstring& hint, COLORREF titleCol = RGB(255, 255, 255));
RECT DrawResultScreen(const std::wstring& title, COLORREF titleCol, const std::vector<std::pair<std::wstring, std::wstring>>& stats, const std::wstring& hint, bool reserveButtons = false);
std::wstring RankIcon(int rank);