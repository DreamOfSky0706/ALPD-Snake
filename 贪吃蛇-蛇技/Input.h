#pragma once
#include "Common.h"
#include "Vec.h"

class Input
{
    bool keys[256]{};
    bool prevKeys[256]{};
    bool lDown_{};
    bool prevLDown_{};
    Vec2 mPos_{};
    Vec2 mDelta_{};
    bool relativeMode_{};
    POINT lastCur_{};
public:
    void beginFrame();
    void endFrame();
    void setRelativeMode(bool on);

    bool down(int vk) const
    {
        return keys[vk & 0xFF];
    }

    bool pressed(int vk) const
    {
        return keys[vk & 0xFF] && !prevKeys[vk & 0xFF];
    }

    bool leftDown() const
    {
        return lDown_;
    }

    bool leftPressed() const
    {
        return lDown_ && !prevLDown_;
    }

    Vec2 mousePos() const
    {
        return mPos_;
    }

    Vec2 mouseDelta() const
    {
        return mDelta_;
    }
};