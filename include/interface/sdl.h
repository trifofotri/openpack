#pragma once

#include <SDL.h>

namespace SDLBackend {
    extern SDL_Window* SDLWindowPtr;
    extern SDL_Renderer* SDLRendererPtr;
    extern bool SDLRunning;

    void CloseEverything();
    int Initialize();
    void RunMainLoop();
}