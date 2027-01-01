#pragma once

#include <roblox/roblox.h>
#include <vector>
#include <mutex>

namespace OPConfig {
    static const char* ConfigFilePath = "saved.json";
    extern int GlobalScriptDebounceMS;
    extern bool MultiThreadedScripts;
    extern std::vector<unsigned int> KillSwitchBinds;
    extern int MonitorIndex;
    
    inline std::mutex AgnosticRobloxMutex;
    extern char AgnosticRobloxProcessName[64];
    extern std::vector<unsigned long long> AgnosticRobloxPIDs;
    extern enum OPRoblox::AgnosticRobloxProcessType AgnosticRobloxProcessType;

    // linux only stuff
#ifdef __linux__
    extern bool PreventRecursion;
    extern int ClipboardMethod;
#endif

    // stuff that's windows-only
#ifdef _WIN32
    extern bool SetForegroundWindowToRoblox;
    extern bool SetForegroundWindowBack;
#endif

    void SaveToFile();
    void LoadFromFile();
}