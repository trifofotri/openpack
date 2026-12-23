#pragma once

#include <spdlog/spdlog.h>
#include <SDL.h>
#include <SDL_video.h>

namespace SDLBackend {
    extern SDL_Window* SDLWindowPtr;
    extern SDL_Renderer* SDLRendererPtr;
    extern bool SDLRunning;

    extern int CurrentScreenIndex;
    extern int CurrentW, CurrentH;
    inline void UpdateMonitorInfo() {
        SDL_DisplayMode _dm = {0};
        SDL_GetDesktopDisplayMode(CurrentScreenIndex, &_dm);
        SDLBackend::CurrentW = _dm.w;
        SDLBackend::CurrentH = _dm.h;
        spdlog::info("SDLBackend: Using monitor index: {}, w: {}, h: {}", CurrentScreenIndex, _dm.w, _dm.h);
    }

    void CloseEverything();
    int Initialize();
    void RunMainLoop();
}