#pragma once

#include "Core/Layer.h"

class OverlayLayer final : public Core::Layer
{
public:
    bool OnEvent(Core::Application& application, const SDL_Event& event) override;
    void OnRender(SDL_Renderer* renderer) override;

private:
    bool m_Hovered = false;
};
