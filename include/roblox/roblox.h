#pragma once

#ifdef _WIN32
#include <windows.h>
#include <mutex>  
#include <vector> 
#endif

#include <string>

namespace OPRoblox {
    void InitializeStuff();

    enum AgnosticRobloxProcessType {
        ROBLOX_AGNOSTIC_PROCESS_NAME,
        ROBLOX_AGNOSTIC_PIDS
    };

#ifdef _WIN32
    extern std::vector<DWORD> ClientPIDs;
    extern std::mutex ClientPIDsMutex;

    void UpdateClientPIDsLoop();
    void FocusRobloxWindow();
    void FocusOriginalWindow();
#endif
    
#ifdef _WIN32
    const std::string RecommendedRobloxProcessName = "RobloxPlayerBeta.exe";
#elif __linux__
    const std::string RecommendedRobloxProcessName = "sober";
#else
    const std::string RecommendedRobloxProcessName;
#endif

    void FreezeGame();
    void UnfreezeGame();
}