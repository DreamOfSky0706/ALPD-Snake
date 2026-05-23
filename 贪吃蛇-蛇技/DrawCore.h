#pragma once
#include "Common.h"
#include "Vec.h"
#include "MathUtils.h"

void DrawStr(int x, int y, int size, COLORREF c, const std::wstring& t);
void DrawBold(int x, int y, int size, COLORREF c, const std::wstring& t);
void DrawCentered(const RECT& rc, int size, COLORREF c, const std::wstring& t);
void DrawCenteredX(int cx, int y, int size, COLORREF c, const std::wstring& t);
void DrawDivider(int x0, int x1, int y, COLORREF c);
void DrawBar(int x, int y, int w, int h, double ratio, COLORREF fill, COLORREF bg);
void DrawBtn(const RECT& rc, const std::wstring& t, bool hov, COLORREF accent, int fontSize = 24);
void DrawTriBtn(int cx, int cy, int size, bool left, bool hov, COLORREF accent);
void DrawPageBg();
void DrawBackBtn(bool hov);