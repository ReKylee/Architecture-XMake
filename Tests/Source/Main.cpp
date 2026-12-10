#include "Core/Application.h"

#include <SDL3/SDL_main.h>
#include <stdexcept>
#include <vector>

namespace {

enum Step
{
    OverlayConsumed,
    OverlayPassed,
    OriginalEvent,
    OriginalCallbackEnd,
    OriginalDestroyed,
    ReplacementUpdate,
    ReplacementRender
};

struct TestState
{
    Uint32 EventType = 0;
    std::vector<Step> Trace;
};

void Require(bool condition, const char* message)
{
    if (!condition)
        throw std::runtime_error(message);
}

class Replacement final : public Core::Layer
{
public:
    explicit Replacement(TestState& state) : m_State(state) {}

    void OnUpdate(Core::Application& application, float) override
    {
        m_State.Trace.push_back(ReplacementUpdate);
        if (++m_Updates == 2)
            application.Stop();
    }

    void OnRender(SDL_Renderer*) override
    {
        m_State.Trace.push_back(ReplacementRender);
    }

private:
    TestState& m_State;
    int m_Updates = 0;
};

class Original final : public Core::Layer
{
public:
    explicit Original(TestState& state) : m_State(state) {}
    ~Original() override { m_State.Trace.push_back(OriginalDestroyed); }

    bool OnEvent(Core::Application& application, const SDL_Event& event) override
    {
        if (event.type != m_State.EventType)
            return false;

        Require(event.user.code == 2, "Handled event reached the lower layer");
        m_State.Trace.push_back(OriginalEvent);
        application.TransitionTo<Replacement>(*this, m_State);

        // The current layer must remain alive until this callback returns.
        Require(m_State.Trace.back() == OriginalEvent, "Transition destroyed the active layer");
        m_State.Trace.push_back(OriginalCallbackEnd);
        return true;
    }

    void OnUpdate(Core::Application&, float) override
    {
        throw std::runtime_error("Expected queued transition before update");
    }

private:
    TestState& m_State;
};

class Overlay final : public Core::Layer
{
public:
    explicit Overlay(TestState& state) : m_State(state) {}

    bool OnEvent(Core::Application&, const SDL_Event& event) override
    {
        if (event.type != m_State.EventType)
            return false;

        const bool handled = event.user.code == 1;
        m_State.Trace.push_back(handled ? OverlayConsumed : OverlayPassed);
        return handled;
    }

private:
    TestState& m_State;
};

void TestApplication()
{
    Require(SDL_SetHintWithPriority(SDL_HINT_VIDEO_DRIVER, "dummy", SDL_HINT_OVERRIDE),
            "Could not select dummy video driver");
    Require(SDL_SetHintWithPriority(SDL_HINT_RENDER_DRIVER, "software", SDL_HINT_OVERRIDE),
            "Could not select software renderer");

    TestState state;
    state.Trace.reserve(16);
    Core::Application application({.Name = "CoreTests", .Width = 64, .Height = 64, .VSync = false});

    state.EventType = SDL_RegisterEvents(1);
    Require(state.EventType != 0, "Could not register test event");

    application.PushLayer<Original>(state);
    application.PushLayer<Overlay>(state);

    SDL_Event event{};
    event.type = state.EventType;
    event.user.code = 1;
    Require(SDL_PushEvent(&event), "Could not enqueue consumed event");

    event.user.code = 2;
    Require(SDL_PushEvent(&event), "Could not enqueue transition event");
    application.Run();

    Require(application.GetLayer<Original>() == nullptr, "Original layer was not replaced");
    Require(application.GetLayer<Replacement>() != nullptr, "Replacement layer is missing");

    const std::vector<Step> expected{
        OverlayConsumed, OverlayPassed, OriginalEvent, OriginalCallbackEnd,
        OriginalDestroyed, ReplacementUpdate, ReplacementRender, ReplacementUpdate
    };
    Require(state.Trace == expected, "Event, transition, or frame ordering was incorrect");
}

}

int main(int, char**)
{
    try
    {
        TestApplication();
        SDL_Log("Core tests passed");
        return 0;
    }
    catch (const std::exception& error)
    {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "%s", error.what());
        return 1;
    }
}
