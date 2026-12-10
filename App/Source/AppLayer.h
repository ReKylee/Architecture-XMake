#pragma once

#include "Core/Layer.h"

class AppLayer final : public Core::Layer
{
public:
    bool OnEvent(Core::Application& application, const SDL_Event& event) override;
    void OnUpdate(Core::Application&, float timestep) override;
    void OnRender(SDL_Renderer* renderer) override;

private:
    SDL_FPoint m_Position{480.0f, 270.0f};
    SDL_FPoint m_Target{480.0f, 270.0f};
};
