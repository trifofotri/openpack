#include <interface/sdl.h>
#include <interface/imgui.h>
#include <interface/default_theme.h>

#include <imgui.h>
#include <backends/imgui_impl_sdl2.h>
#include <backends/imgui_impl_sdlrenderer2.h>

SDL_Window* SDLBackend::SDLWindowPtr = nullptr;
SDL_Renderer* SDLBackend::SDLRendererPtr = nullptr;
bool SDLBackend::SDLRunning = false;

int SDLBackend::CurrentScreenIndex = 0;
int SDLBackend::CurrentW = 0;
int SDLBackend::CurrentH = 0;

int SDLBackend::Initialize() {
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        spdlog::error("SDLBackend: Couldn't initialize SDL: {}", SDL_GetError());
        return -1;
    }

    SDLWindowPtr = SDL_CreateWindow(
        "openpack",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        350,
        450,
        SDL_WINDOW_SHOWN
    );

    if (!SDLWindowPtr) {
        spdlog::error("SDLBackend: Couldn't create SDL window: {}", SDL_GetError());
        return -2;
    }

    SDLRendererPtr = SDL_CreateRenderer(SDLWindowPtr, -1, SDL_RENDERER_PRESENTVSYNC);

    if (!SDLRendererPtr) {
        spdlog::error("SDLBackend: Couldn't create SDL renderer: {}", SDL_GetError());
        return -3;
    }
    
    SDLBackend::UpdateMonitorInfo(); // updates CurrentW and CurrentH of CurrentScreenIndex

    IMGUI_CHECKVERSION();

    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    
    ImGuiStyle& s = ImGui::GetStyle();
    s = GetImGuiDefaultCoilpackStyle();

    ImGui_ImplSDL2_InitForSDLRenderer(SDLBackend::SDLWindowPtr, SDLBackend::SDLRendererPtr);
    ImGui_ImplSDLRenderer2_Init(SDLBackend::SDLRendererPtr);

    CoilpackImGui::Initialize();
    return 0;
}

void SDLBackend::CloseEverything() {
    ImGui_ImplSDLRenderer2_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();

    if (SDLRendererPtr) SDL_DestroyRenderer(SDLRendererPtr);
    if (SDLWindowPtr) SDL_DestroyWindow(SDLWindowPtr);
    SDL_Quit();
}

void SDLBackend::RunMainLoop() {
    SDLBackend::SDLRunning = true;
    while (SDLBackend::SDLRunning) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) {
                SDLBackend::SDLRunning = false;
            }
            ImGui_ImplSDL2_ProcessEvent(&e);
        }

        ImGui_ImplSDLRenderer2_NewFrame();
        ImGui_ImplSDL2_NewFrame();
        ImGui::NewFrame();

        ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
        ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);

        ImGui::Begin("coilpack", NULL, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoResize);

        CoilpackImGui::DrawFrame();

        ImGui::End();

        ImGui::Render();

        SDL_SetRenderDrawColor(SDLBackend::SDLRendererPtr, 0, 0, 0, 0);
        SDL_RenderClear(SDLBackend::SDLRendererPtr);

        ImGui_ImplSDLRenderer2_RenderDrawData(ImGui::GetDrawData(), SDLBackend::SDLRendererPtr);

        SDL_RenderPresent(SDLBackend::SDLRendererPtr);
    }
}