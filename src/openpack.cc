#include <openpack.h>
#include <spdlog/spdlog.h>
#include <interface/sdl.h>
#include <script/script_manager.h>
#include <input/common.h>

bool OP::globalDebounce = false;
unsigned long long OP::globalLastTriggerTime = 0;

int main(void) {
    spdlog::info("Welcome to openpack!");

    ScriptManager::InstallScript("scripts/main.lua");
    ScriptManager::InstallScript("scripts/main2.lua");
    ScriptManager::InstallScript("scripts/main3.lua");

    InputCommon::Initialize();
    InputCommon::Looping = true;
    InputCommon::MainLoopThread = std::thread(InputCommon::MainLoop);
    InputCommon::MainLoopThread.detach();
    
    int ires = SDLBackend::Initialize();
    if (ires < 0) return ires;

    SDLBackend::RunMainLoop();

    SDLBackend::CloseEverything();
    return 0;
}