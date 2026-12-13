#include <config/config.h>

int OPConfig::GlobalScriptDebounceMS = 2000;
bool OPConfig::MultiThreadedScripts = false;
std::vector<unsigned int> OPConfig::KillSwitchBinds;

    // linux only
#ifdef __linux__
    bool OPConfig::PreventRecursion = false;
#endif

    // stuff that's windows-only
#ifdef _WIN32
    bool OPConfig::SetForegroundWindowToRoblox = false;
    bool OPConfig::SetForegroundWindowBack = false;
#endif
