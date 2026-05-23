#pragma once
#include "Common.h"
#include "GameTypes.h"

namespace DemoArt
{
    void drawClassic(int lx, int ty, int w, int h);
    void draw2D(int lx, int ty, int w, int h);
    void draw3D(int lx, int ty, int w, int h);
    void drawSub(int lx, int ty, int w, int h, int group, int subIdx);
}