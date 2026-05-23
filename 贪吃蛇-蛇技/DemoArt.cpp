#include "DemoArt.h"
#include "MathUtils.h"

namespace DemoArt
{
    void drawClassic(int lx, int ty, int w, int h)
    {
        setfillcolor(RGB(14, 20, 32));
        solidrectangle(lx, ty, lx + w, ty + h);
        int gs = 16;
        int cols = w / gs;
        int rows = h / gs;
        int offX = lx + (w - cols * gs) / 2;
        int offY = ty + (h - rows * gs) / 2;
        setlinecolor(RGB(20, 30, 48));
        for (int c = 0; c <= cols; ++c)
        {
            line(offX + c * gs, offY, offX + c * gs, offY + rows * gs);
        }
        for (int r = 0; r <= rows; ++r)
        {
            line(offX, offY + r * gs, offX + cols * gs, offY + r * gs);
        }
        int snakeBody[][2] = { {8,6},{7,6},{6,6},{5,6},{4,6},{3,6},{3,7},{3,8} };
        for (int i = 0; i < 8; ++i)
        {
            int gx = snakeBody[i][0];
            int gy = snakeBody[i][1];
            if (gx < cols && gy < rows)
            {
                COLORREF col = BlendColor(RGB(70, 230, 120), RGB(20, 80, 40), i * 0.08);
                setfillcolor(col);
                solidrectangle(offX + gx * gs + 1, offY + gy * gs + 1, offX + (gx + 1) * gs - 1, offY + (gy + 1) * gs - 1);
            }
        }
        setlinecolor(RGB(240, 244, 255));
        if (8 < cols && 6 < rows)
        {
            rectangle(offX + 8 * gs, offY + 6 * gs, offX + 9 * gs, offY + 7 * gs);
        }
        int foodPos[][2] = { {12,4},{6,10},{15,8} };
        setfillcolor(RGB(255, 190, 60));
        for (int i = 0; i < 3; ++i)
        {
            int gx = foodPos[i][0];
            int gy = foodPos[i][1];
            if (gx < cols && gy < rows)
            {
                solidrectangle(offX + gx * gs + 3, offY + gy * gs + 3, offX + (gx + 1) * gs - 3, offY + (gy + 1) * gs - 3);
            }
        }
    }

    void draw2D(int lx, int ty, int w, int h)
    {
        setfillcolor(RGB(11, 16, 24));
        solidrectangle(lx, ty, lx + w, ty + h);
        setlinecolor(RGB(17, 26, 40));
        for (int x = 0; x < w; x += 30)
        {
            line(lx + x, ty, lx + x, ty + h);
        }
        for (int y = 0; y < h; y += 30)
        {
            line(lx, ty + y, lx + w, ty + y);
        }
        int cx = lx + w / 2;
        int cy = ty + h / 2;
        for (int i = 8; i >= 0; --i)
        {
            setfillcolor(BlendColor(RGB(80, 170, 255), RGB(30, 60, 120), i / 8.0));
            solidcircle(cx - 80 + i * 12, cy - 20, 7);
        }
        setlinecolor(RGB(240, 244, 255));
        circle(cx - 80, cy - 20, 9);
        for (int i = 6; i >= 0; --i)
        {
            setfillcolor(BlendColor(RGB(255, 130, 90), RGB(120, 40, 20), i / 6.0));
            solidcircle(cx + 50 - i * 11, cy + 25, 6);
        }
        setlinecolor(RGB(240, 244, 255));
        circle(cx + 50, cy + 25, 8);
        setfillcolor(RGB(90, 215, 255));
        solidcircle(cx + 20, cy - 30, 3);
        solidcircle(cx - 40, cy + 10, 3);
        setfillcolor(RGB(255, 188, 60));
        solidcircle(cx, cy + 40, 5);
    }

    void draw3D(int lx, int ty, int w, int h)
    {
        setfillcolor(RGB(8, 12, 22));
        solidrectangle(lx, ty, lx + w, ty + h);
        int cx = lx + w / 2;
        int cy = ty + h / 2;
        setlinecolor(RGB(35, 55, 90));
        int bx = 60;
        int by = 40;
        int off = 25;
        rectangle(cx - bx, cy - by, cx + bx, cy + by);
        rectangle(cx - bx + off, cy - by - off, cx + bx + off, cy + by - off);
        line(cx - bx, cy - by, cx - bx + off, cy - by - off);
        line(cx + bx, cy - by, cx + bx + off, cy - by - off);
        line(cx + bx, cy + by, cx + bx + off, cy + by - off);
        for (int i = 5; i >= 0; --i)
        {
            setfillcolor(BlendColor(RGB(200, 120, 255), RGB(80, 40, 130), i / 5.0));
            solidcircle(cx - 30 + i * 14, cy + 5 - i * 4, 8 - i);
        }
        setlinecolor(RGB(240, 244, 255));
        circle(cx - 30, cy + 5, 10);
    }

    void drawSub(int lx, int ty, int w, int h, int group, int subIdx)
    {
        if (group == 0)
        {
            drawClassic(lx, ty, w, h);
            return;
        }
        if (group == 2)
        {
            draw3D(lx, ty, w, h);
            return;
        }
        draw2D(lx, ty, w, h);
        int cx = lx + w / 2;
        int cy = ty + h / 2;
        switch (subIdx)
        {
        case 1:
            setlinecolor(RGB(210, 90, 75));
            circle(cx, cy, std::min(w, h) / 3);
            break;
        case 2:
            setlinecolor(RGB(240, 205, 82));
            circle(cx, cy - 20, 20);
            circle(cx - 40, cy + 25, 15);
            break;
        case 3:
            setlinecolor(PortalColor(0));
            circle(cx - 50, cy, 16);
            circle(cx + 50, cy, 16);
            setlinecolor(PortalColor(1));
            circle(cx - 20, cy + 30, 14);
            circle(cx + 30, cy - 25, 14);
            break;
        case 4:
            setfillcolor(RGB(6, 8, 14));
            solidrectangle(lx, ty, lx + w / 4, ty + h);
            solidrectangle(lx + w * 3 / 4, ty, lx + w, ty + h);
            solidrectangle(lx, ty, lx + w, ty + h / 4);
            solidrectangle(lx, ty + h * 3 / 4, lx + w, ty + h);
            break;
        case 5:
            setlinecolor(RGB(140, 65, 220));
            for (int r = 3; r > 0; --r)
            {
                circle(cx, cy, r * 15);
            }
            setfillcolor(RGB(200, 40, 60));
            solidcircle(cx, cy, 4);
            break;
        }
    }
}
