#include "Core/Application.h"
#include "AppLayer.h"
#include "OverlayLayer.h"

#include <SDL3/SDL_main.h>
#include <exception>

int main(int, char**)
{
    try
    {
        Core::Application application({.Name = "Architecture | SDL3"});
        application.PushLayer<AppLayer>();
        application.PushLayer<OverlayLayer>();
        application.Run();
        return 0;
    }
    catch (const std::exception& error)
    {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "%s", error.what());
        return 1;
    }
}
