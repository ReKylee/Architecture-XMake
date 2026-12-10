#include "VoidLayer.h"
#include "AppLayer.h"
#include "Core/Application.h"

bool VoidLayer::OnEvent(Core::Application& application, const SDL_Event& event)
{
    if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat && event.key.key == SDLK_2)
    {
        application.TransitionTo<AppLayer>(*this);
        return true;
    }

    return false;
}

void VoidLayer::OnRender(SDL_Renderer* renderer)
{
    SDL_SetRenderDrawColor(renderer, 90, 36, 60, 255);
    SDL_RenderFillRect(renderer, nullptr);
}
