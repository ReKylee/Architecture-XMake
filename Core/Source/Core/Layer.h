#pragma once

#include <SDL3/SDL.h>

namespace Core {

class Application;

class Layer
{
public:
    virtual ~Layer() = default;

    // Return true to stop propagation to layers below this one.
    virtual bool OnEvent(Application&, const SDL_Event&) { return false; }
    virtual void OnUpdate(Application&, float) {}
    virtual void OnRender(SDL_Renderer*) {}
};

}
