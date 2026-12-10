#include "Application.h"

#include <algorithm>
#include <string>

namespace Core {

namespace {
    void CheckSDL(bool success, const char* operation)
    {
        if (!success)
            throw std::runtime_error(std::string(operation) + ": " + SDL_GetError());
    }
}

Application::Runtime::Runtime()
{
    CheckSDL(SDL_Init(SDL_INIT_VIDEO), "SDL_Init");
}

Application::Runtime::~Runtime()
{
    SDL_Quit();
}

Application::Application(const ApplicationSpecification& specification)
{
    SDL_WindowFlags flags = SDL_WINDOW_HIGH_PIXEL_DENSITY;
    if (specification.Resizable)
        flags |= SDL_WINDOW_RESIZABLE;

    m_Window.reset(SDL_CreateWindow(specification.Name.c_str(), specification.Width,
                                    specification.Height, flags));
    CheckSDL(m_Window != nullptr, "SDL_CreateWindow");

    m_Renderer.reset(SDL_CreateRenderer(m_Window.get(), nullptr));
    CheckSDL(m_Renderer != nullptr, "SDL_CreateRenderer");

    // Keep input and rendering in the same logical space, even on high-DPI displays.
    CheckSDL(SDL_SetRenderLogicalPresentation(m_Renderer.get(), specification.Width,
                                             specification.Height,
                                             SDL_LOGICAL_PRESENTATION_LETTERBOX),
             "SDL_SetRenderLogicalPresentation");

    if (specification.VSync && !SDL_SetRenderVSync(m_Renderer.get(), 1))
        SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "VSync unavailable: %s", SDL_GetError());
}

void Application::Run()
{
    if (m_State != RunState::Idle)
        throw std::logic_error("Application::Run is already active");

    m_State = RunState::Running;
    auto lastTime = SDL_GetTicksNS();

    try
    {
        while (m_State == RunState::Running)
        {
            ProcessEvents();
            if (m_State != RunState::Running)
                break;

            const auto now = SDL_GetTicksNS();
            const auto timestep = static_cast<float>(
                std::min(static_cast<double>(now - lastTime) * 1e-9, 0.1));
            lastTime = now;

            for (const auto& layer : m_Layers)
            {
                layer->OnUpdate(*this, timestep);
                if (m_State != RunState::Running)
                    break;
            }

            ApplyTransitions();
            if (m_State != RunState::Running)
                break;

            auto* renderer = m_Renderer.get();
            CheckSDL(SDL_SetRenderDrawColor(renderer, 20, 27, 35, 255), "SDL_SetRenderDrawColor");
            CheckSDL(SDL_RenderClear(renderer), "SDL_RenderClear");

            for (const auto& layer : m_Layers)
                layer->OnRender(renderer);

            ApplyTransitions();
            CheckSDL(SDL_RenderPresent(renderer), "SDL_RenderPresent");
        }
    }
    catch (...)
    {
        m_Transitions.clear();
        m_State = RunState::Idle;
        throw;
    }

    m_Transitions.clear();
    m_State = RunState::Idle;
}

void Application::Stop() noexcept
{
    if (m_State == RunState::Running)
        m_State = RunState::Stopping;
}

void Application::ProcessEvents()
{
    SDL_Event event;
    while (m_State == RunState::Running && SDL_PollEvent(&event))
    {
        // SDL converts mouse/touch/pen coordinates and leaves other event types unchanged.
        if (!SDL_ConvertEventToRenderCoordinates(m_Renderer.get(), &event))
        {
            SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "Event conversion failed: %s", SDL_GetError());
            continue;
        }

        for (auto layer = m_Layers.rbegin(); layer != m_Layers.rend(); ++layer)
        {
            if ((*layer)->OnEvent(*this, event) || m_State != RunState::Running)
                break;
        }

        ApplyTransitions();

        if (event.type == SDL_EVENT_QUIT ||
            (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED &&
             event.window.windowID == SDL_GetWindowID(m_Window.get())))
            Stop();
    }
}

void Application::QueueTransition(Layer& from, std::unique_ptr<Layer> replacement)
{
    const auto layer = std::ranges::find_if(m_Layers,
        [&from](const auto& entry) { return entry.get() == &from; });

    if (layer == m_Layers.end())
        throw std::logic_error("Transition source is not on the layer stack");

    const auto index = static_cast<std::size_t>(layer - m_Layers.begin());
    const auto pending = std::ranges::find(m_Transitions, index, &PendingTransition::Index);
    if (pending != m_Transitions.end())
        pending->Replacement = std::move(replacement);
    else
        m_Transitions.push_back({index, std::move(replacement)});
}

void Application::ApplyTransitions()
{
    for (auto& transition : m_Transitions)
        m_Layers[transition.Index] = std::move(transition.Replacement);

    m_Transitions.clear();
}

}
