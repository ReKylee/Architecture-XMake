#pragma once

#include "Layer.h"

#include <concepts>
#include <cstddef>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace Core {

struct ApplicationSpecification
{
    std::string Name = "Architecture";
    int Width = 960;
    int Height = 540;
    bool Resizable = true;
    bool VSync = true;
};

class Application
{
public:
    explicit Application(const ApplicationSpecification& specification = {});
    ~Application() = default;

    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;
    Application(Application&&) = delete;
    Application& operator=(Application&&) = delete;

    void Run();
    void Stop() noexcept;

    // Populate the stack before entering the main loop.
    template<std::derived_from<Layer> T, typename... Args>
    T& PushLayer(Args&&... args)
    {
        if (m_State != RunState::Idle)
            throw std::logic_error("PushLayer must be called outside Run");

        auto layer = std::make_unique<T>(std::forward<Args>(args)...);
        auto& result = *layer;
        m_Layers.push_back(std::move(layer));
        return result;
    }

    template<std::derived_from<Layer> T>
    [[nodiscard]] T* GetLayer() const noexcept
    {
        for (const auto& layer : m_Layers)
            if (auto* result = dynamic_cast<T*>(layer.get()))
                return result;

        return nullptr;
    }

    // The old layer stays alive until the current dispatch/update phase ends.
    template<std::derived_from<Layer> T, typename... Args>
    void TransitionTo(Layer& from, Args&&... args)
    {
        if (m_State == RunState::Running)
            QueueTransition(from, std::make_unique<T>(std::forward<Args>(args)...));
    }

    [[nodiscard]] SDL_Window* GetWindow() const noexcept { return m_Window.get(); }
    [[nodiscard]] SDL_Renderer* GetRenderer() const noexcept { return m_Renderer.get(); }

private:
    struct Runtime
    {
        Runtime();
        ~Runtime();
    };

    enum class RunState { Idle, Running, Stopping };

    struct PendingTransition
    {
        std::size_t Index;
        std::unique_ptr<Layer> Replacement;
    };

    void ProcessEvents();
    void QueueTransition(Layer& from, std::unique_ptr<Layer> replacement);
    void ApplyTransitions();

    // Destruction order is intentional: layers, renderer, window, SDL.
    Runtime m_Runtime;
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> m_Window{nullptr, SDL_DestroyWindow};
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> m_Renderer{nullptr, SDL_DestroyRenderer};
    std::vector<std::unique_ptr<Layer>> m_Layers;
    std::vector<PendingTransition> m_Transitions;
    RunState m_State = RunState::Idle;
};

}
