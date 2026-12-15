#pragma once

#ifdef _WIN32
#include <windows.h>
#include <mutex>  
#include <vector> 
#endif

namespace OPRoblox {
    void InitializeStuff();
    
#ifdef _WIN32
    extern std::vector<DWORD> ClientPIDs;
    extern std::mutex ClientPIDsMutex;

    void UpdateClientPIDsLoop();
    void FocusRobloxWindow();
    void FocusOriginalWindow();
#endif
}