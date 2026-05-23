#pragma once

class App;

class Scene
{
public:
    virtual ~Scene() = default;
    virtual void onEnter(App&)
    {
    }
    virtual void onExit(App&)
    {
    }
    virtual void update(App& app, double dt) = 0;
    virtual void render(App& app) = 0;
};