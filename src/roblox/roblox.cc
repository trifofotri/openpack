#include <roblox/roblox.h>

#include <thread>

void OPRoblox::InitializeStuff() {
#ifdef _WIN32
    std::thread robloxWatchdogThread(OPRoblox::UpdateClientPIDsLoop);
    robloxWatchdogThread.detach();
#endif
}