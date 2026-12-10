#include "OverlayLayer.h"
#include "AppLayer.h"
#include "VoidLayer.h"
#include "Core/Application.h"

namespace {
    constexpr SDL_FRect Button{24.0f, 60.0f, 144.0f, 36.0f};

    bool IsHovered(float x, float y)
    {
        const SDL_FPoint point{x, y};
        return SDL_PointInRectFloat(&point, &Button);
    }
}

bool OverlayLayer::OnEvent(Core::Application& application, const SDL_Event& event)
{
    if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE)
    {
        application.Stop();
        return true;
    }

    if (event.type == SDL_EVENT_MOUSE_MOTION)
        m_Hovered = IsHovered(event.motion.x, event.motion.y);
    else if (event.type == SDL_EVENT_WINDOW_MOUSE_LEAVE)
        m_Hovered = false;
    else if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN && event.button.button == SDL_BUTTON_LEFT)
    {
        m_Hovered = IsHovered(event.button.x, event.button.y);
        if (!m_Hovered)
            return false;

        if (auto* layer = application.GetLayer<VoidLayer>())
            application.TransitionTo<AppLayer>(*layer);
        else if (auto* layer = application.GetLayer<AppLayer>())
            application.TransitionTo<VoidLayer>(*layer);

        return true;
    }

    return false;
}

void OverlayLayer::OnRender(SDL_Renderer* renderer)
{
    if (m_Hovered)
        SDL_SetRenderDrawColor(renderer, 65, 88, 101, 255);
    else
        SDL_SetRenderDrawColor(renderer, 40, 55, 68, 255);

    SDL_RenderFillRect(renderer, &Button);
    SDL_SetRenderDrawColor(renderer, 230, 236, 241, 255);
    SDL_RenderDebugText(renderer, 24.0f, 24.0f, "Click to move | 1 / 2: switch layers | Esc: quit");
    SDL_RenderDebugText(renderer, Button.x + 20.0f, Button.y + 14.0f, "Switch layer");
}
