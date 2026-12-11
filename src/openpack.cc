#include <chrono>
#include <openpack.h>
#include <spdlog/spdlog.h>
#include <SDL_main.h>
#include <interface/sdl.h>
#include <script/script_manager.h>
#include <input/common.h>
#include <thread>

bool OP::globalDebounce = false;
unsigned long long OP::globalLastTriggerTime = 0;

int main(int argc, char** argv) {
    spdlog::info("Welcome to openpack!");

    ScriptManager::InstallScript("scripts/main.lua");
    ScriptManager::InstallScript("scripts/main2.lua");
    ScriptManager::InstallScript("scripts/main3.lua");

    InputCommon::HoldKey("W");
    std::this_thread::sleep_for(std::chrono::milliseconds(7000));
    InputCommon::ReleaseKey("W");

    InputCommon::Looping = true;
    InputCommon::MainLoopThread = std::thread(InputCommon::MainLoop);
    InputCommon::MainLoopThread.detach();
    
    int ires = SDLBackend::Initialize();
    if (ires < 0) return ires;

    SDLBackend::RunMainLoop();

    SDLBackend::CloseEverything();
    return 0;
}