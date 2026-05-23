#include "Input.h"

void Input::beginFrame()
{
    for (int i = 0; i < 256; ++i)
    {
        prevKeys[i] = keys[i];
    }
    prevLDown_ = lDown_;
    for (int i = 0; i < 256; ++i)
    {
        keys[i] = (GetAsyncKeyState(i) & 0x8000) != 0;
    }
    lDown_ = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
    POINT cur;
    GetCursorPos(&cur);
    HWND hwnd = GetHWnd();
    if (relativeMode_)
    {
        mDelta_ = Vec2(static_cast<double>(cur.x - lastCur_.x), static_cast<double>(cur.y - lastCur_.y));
        RECT rc;
        GetClientRect(hwnd, &rc);
        POINT center = { (rc.left + rc.right) / 2,(rc.top + rc.bottom) / 2 };
        ClientToScreen(hwnd, &center);
        SetCursorPos(center.x, center.y);
        lastCur_ = center;
    }
    else
    {
        ScreenToClient(hwnd, &cur);
        mPos_ = Vec2(static_cast<double>(cur.x), static_cast<double>(cur.y));
        mDelta_ = Vec2();
    }
}

void Input::endFrame()
{
}

void Input::setRelativeMode(bool on)
{
    relativeMode_ = on;
    if (on)
    {
        HWND hwnd = GetHWnd();
        RECT rc;
        GetClientRect(hwnd, &rc);
        POINT center = { (rc.left + rc.right) / 2,(rc.top + rc.bottom) / 2 };
        ClientToScreen(hwnd, &center);
        SetCursorPos(center.x, center.y);
        lastCur_ = center;
        ShowCursor(FALSE);
    }
    else
    {
        ShowCursor(TRUE);
    }
}