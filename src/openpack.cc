#include <SDL_video.h>
#include <openpack.h>
#include <interface/sdl.h>
#include <script/script_manager.h>
#include <input/common.h>
#include <roblox/roblox.h>
#include <config/config.h>

#include <spdlog/spdlog.h>
#include <SDL_main.h>

#include <thread>

bool OP::globalDebounce = false;
unsigned long long OP::globalLastTriggerTime = 0;

int main(int argc, char** argv) {
    spdlog::info("OP: Welcome to openpack!");
    OPConfig::LoadFromFile();

    ScriptManager::InstallScript("scripts/main.lua");
    ScriptManager::InstallScript("scripts/main2.lua");
    ScriptManager::InstallScript("scripts/main3.lua");

    int _sdlires = SDLBackend::Initialize(); // sdl backend gets initialized before input main loop because linux
    if (_sdlires < 0) return _sdlires;       // input backend needs monitor width and height for abs ioctls 

    InputCommon::Looping = true;
    InputCommon::MainLoopThread = std::thread(InputCommon::MainLoop);
    InputCommon::MainLoopThread.detach();

    OPRoblox::InitializeStuff();

    SDLBackend::RunMainLoop();
    SDLBackend::CloseEverything();
    
    OPConfig::SaveToFile();
    spdlog::info("OP: Goodbye :)");
    return 0;
}