#include <roblox/roblox.h>
#include <config/config.h>

#include <procctrl.hpp>

void OPRoblox::FreezeGame() {
    std::lock_guard<std::mutex> lock(OPConfig::AgnosticRobloxMutex);
    if (OPConfig::AgnosticRobloxProcessType == OPRoblox::AgnosticRobloxProcessType::ROBLOX_AGNOSTIC_PROCESS_NAME) {
        procctrl::suspend_processes_by_name(OPConfig::AgnosticRobloxProcessName);
    } else if (OPConfig::AgnosticRobloxProcessType == OPRoblox::AgnosticRobloxProcessType::ROBLOX_AGNOSTIC_PIDS) {
        for (auto& pid : OPConfig::AgnosticRobloxPIDs) {
            procctrl::set_process_suspended(pid, true);
        }
    }
}

void OPRoblox::UnfreezeGame() {
    std::lock_guard<std::mutex> lock(OPConfig::AgnosticRobloxMutex);
    if (OPConfig::AgnosticRobloxProcessType == OPRoblox::AgnosticRobloxProcessType::ROBLOX_AGNOSTIC_PROCESS_NAME) {
        procctrl::resume_processes_by_name(OPConfig::AgnosticRobloxProcessName);
    } else if (OPConfig::AgnosticRobloxProcessType == OPRoblox::AgnosticRobloxProcessType::ROBLOX_AGNOSTIC_PIDS) {
        for (auto& pid : OPConfig::AgnosticRobloxPIDs) {
            procctrl::set_process_suspended(pid, false);
        }
    }
}