#include "BgSnake.h"

static BgSnake gBg;

BgSnake& GetBgSnake()
{
    return gBg;
}

bool BgSnake::isWall(int gx, int gy)const
{
    for (const auto& w : walls)
    {
        if (iround(w.x) == gx && iround(w.y) == gy)
        {
            return true;
        }
    }
    return false;
}

bool BgSnake::isBody(int gx, int gy)const
{
    for (const auto& b : body)
    {
        if (iround(b.x) == gx && iround(b.y) == gy)
        {
            return true;
        }
    }
    return false;
}

bool BgSnake::isFree(int gx, int gy)const
{
    return gx >= 0 && gx < cols && gy >= 0 && gy < rows && !isWall(gx, gy) && !isBody(gx, gy);
}

void BgSnake::placeFood()
{
    for (int att = 0; att < 2000; ++att)
    {
        int fx = RandInt(0, cols - 1);
        int fy = RandInt(0, rows - 1);
        if (isFree(fx, fy))
        {
            food = Vec2(fx, fy);
            return;
        }
    }
}

void BgSnake::respawn()
{
    for (const auto& b : body)
    {
        walls.push_back(b);
    }
    if (walls.size() > 500)
    {
        walls.erase(walls.begin(), walls.begin() + 200);
    }
    body.clear();
    for (int att = 0; att < 2000; ++att)
    {
        int sx = RandInt(3, cols - 4);
        int sy = RandInt(3, rows - 4);
        if (isFree(sx, sy) && isFree(sx + 1, sy) && isFree(sx - 1, sy))
        {
            for (int i = 0; i < 4; ++i)
            {
                body.push_back(Vec2(sx - i, sy));
            }
            dir = { 1,0 };
            skin = RandomSkin();
            placeFood();
            return;
        }
    }
    walls.clear();
    Vec2 start(cols / 2, rows / 2);
    for (int i = 0; i < 4; ++i)
    {
        body.push_back(Vec2(start.x - i, start.y));
    }
    dir = { 1,0 };
    skin = RandomSkin();
    placeFood();
}

void BgSnake::ensureInit()
{
    if (inited)
    {
        return;
    }
    inited = true;
    offX = (WINDOW_W - cols * cellSize) / 2;
    offY = (WINDOW_H - rows * cellSize) / 2;
    skin = RandomSkin();
    Vec2 start(cols / 2, rows / 2);
    for (int i = 0; i < 6; ++i)
    {
        body.push_back(Vec2(start.x - i, start.y));
    }
    placeFood();
}

void BgSnake::update(double dt)
{
    moveTimer += dt;
    if (moveTimer < moveInterval)
    {
        return;
    }
    moveTimer -= moveInterval;
    Vec2 head = body[0];
    Vec2 toFood = food - head;
    double foodDist = toFood.length();
    Vec2 foodDir = foodDist > 0.1 ? toFood / foodDist : dir;
    Vec2 dirs[4] = { {1,0},{-1,0},{0,1},{0,-1} };
    Vec2 best = dir;
    double bestSc = -1e18;
    for (auto& d : dirs)
    {
        if (d.x == -dir.x && d.y == -dir.y)
        {
            continue;
        }
        Vec2 nh = head + d;
        int nx = iround(nh.x);
        int ny = iround(nh.y);
        if (!isFree(nx, ny))
        {
            continue;
        }
        double sc = 0;
        if (nx == iround(food.x) && ny == iround(food.y))
        {
            sc += 100;
        }
        sc += Dot(d, foodDir) * 8.0;
        if (d.x == dir.x && d.y == dir.y)
        {
            sc += 2.5;
        }
        int clear = 0;
        Vec2 look = nh;
        for (int step = 0; step < 5; ++step)
        {
            look = look + d;
            if (isFree(iround(look.x), iround(look.y)))
            {
                clear++;
            }
            else
            {
                break;
            }
        }
        sc += clear * 1.5;
        int exits = 0;
        for (auto& d2 : dirs)
        {
            if (d2.x == -d.x && d2.y == -d.y)
            {
                continue;
            }
            Vec2 nh2 = nh + d2;
            if (isFree(iround(nh2.x), iround(nh2.y)))
            {
                exits++;
            }
        }
        if (exits == 0)
        {
            sc -= 60;
        }
        if (nx <= 1 || nx >= cols - 2 || ny <= 1 || ny >= rows - 2)
        {
            sc -= 2;
        }
        if (sc > bestSc)
        {
            bestSc = sc;
            best = d;
        }
    }
    dir = best;
    Vec2 nh = head + dir;
    if (!isFree(iround(nh.x), iround(nh.y)))
    {
        respawn();
        return;
    }
    body.insert(body.begin(), nh);
    if (iround(nh.x) == iround(food.x) && iround(nh.y) == iround(food.y))
    {
        placeFood();
    }
    else
    {
        body.pop_back();
    }
}

void BgSnake::draw()const
{
    setfillcolor(RGB(8, 10, 18));
    solidrectangle(0, 0, WINDOW_W, WINDOW_H);
    setlinecolor(RGB(12, 17, 28));
    for (int x = 0; x <= cols; ++x)
    {
        line(offX + x * cellSize, offY, offX + x * cellSize, offY + rows * cellSize);
    }
    for (int y = 0; y <= rows; ++y)
    {
        line(offX, offY + y * cellSize, offX + cols * cellSize, offY + y * cellSize);
    }
    setlinecolor(RGB(28, 42, 68));
    rectangle(offX - 1, offY - 1, offX + cols * cellSize + 1, offY + rows * cellSize + 1);
    for (const auto& w : walls)
    {
        setfillcolor(RGB(24, 18, 18));
        int px = offX + iround(w.x) * cellSize;
        int py = offY + iround(w.y) * cellSize;
        solidrectangle(px + 1, py + 1, px + cellSize - 1, py + cellSize - 1);
    }
    {
        int fx = offX + iround(food.x) * cellSize;
        int fy = offY + iround(food.y) * cellSize;
        setfillcolor(RGB(110, 82, 26));
        solidrectangle(fx + 3, fy + 3, fx + cellSize - 3, fy + cellSize - 3);
    }
    int total = (int)body.size();
    for (int i = total - 1; i >= 0; --i)
    {
        COLORREF col = SkinColor(skin, i, total);
        col = BlendColor(col, RGB(8, 10, 18), 0.60);
        setfillcolor(col);
        int px = offX + iround(body[i].x) * cellSize;
        int py = offY + iround(body[i].y) * cellSize;
        solidrectangle(px + 1, py + 1, px + cellSize - 1, py + cellSize - 1);
        if (i == 0)
        {
            setlinecolor(BlendColor(RGB(240, 244, 255), RGB(8, 10, 18), 0.55));
            rectangle(px, py, px + cellSize, py + cellSize);
        }
    }
}
