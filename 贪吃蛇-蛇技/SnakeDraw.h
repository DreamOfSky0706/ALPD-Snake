#pragma once
#include "Common.h"
#include "Vec.h"
#include "GameTypes.h"

void DrawSnake2D(const std::vector<Vec2>& body, double radius, const SkinDef& skin, const Vec2& dir, bool showEyes, bool showCrown, const Vec2& camera, bool anchor = false);