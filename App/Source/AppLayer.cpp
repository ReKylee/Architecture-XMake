#include "AppLayer.h"
#include "VoidLayer.h"
#include "Core/Application.h"

#include <algorithm>

bool AppLayer::OnEvent(Core::Application& application, const SDL_Event& event)
{
    if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat && event.key.key == SDLK_1)
    {
        application.TransitionTo<VoidLayer>(*this);
        return true;
    }

    if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN && event.button.button == SDL_BUTTON_LEFT)
    {
        m_Target = {event.button.x, event.button.y};
        return true;
    }

    return false;
}

void AppLayer::OnUpdate(Core::Application&, float timestep)
{
    const auto blend = std::min(timestep * 10.0f, 1.0f);
    m_Position.x += (m_Target.x - m_Position.x) * blend;
    m_Position.y += (m_Target.y - m_Position.y) * blend;
}

void AppLayer::OnRender(SDL_Renderer* renderer)
{
    const SDL_FRect rect{m_Position.x - 40.0f, m_Position.y - 40.0f, 80.0f, 80.0f};
    SDL_SetRenderDrawColor(renderer, 96, 199, 190, 255);
    SDL_RenderFillRect(renderer, &rect);
}
