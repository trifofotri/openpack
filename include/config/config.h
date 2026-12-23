#pragma once

#include <vector>

namespace OPConfig {
    static const char* ConfigFilePath = "saved.json";
    extern int GlobalScriptDebounceMS;
    extern bool MultiThreadedScripts;
    extern std::vector<unsigned int> KillSwitchBinds;
    extern int MonitorIndex;

    // linux only stuff
#ifdef __linux__
    extern bool PreventRecursion;
#endif

    // stuff that's windows-only
#ifdef _WIN32
    extern bool SetForegroundWindowToRoblox;
    extern bool SetForegroundWindowBack;
#endif

    void SaveToFile();
    void LoadFromFile();
}