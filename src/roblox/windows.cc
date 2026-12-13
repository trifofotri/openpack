#include <chrono>
#include <roblox/roblox.h>
#include <thread>

std::vector<DWORD> OPRoblox::ClientPIDs;
std::mutex OPRoblox::ClientPIDsMutex;

static HWND FindWindowByPID(DWORD pid) {
    HWND hwnd = nullptr;
    while ((hwnd = FindWindowExW(nullptr, hwnd, nullptr, nullptr))) {
        DWORD owner = 0;
        GetWindowThreadProcessId(hwnd, &owner);
        if (owner == pid && IsWindowVisible(hwnd) && !GetWindow(hwnd, GW_OWNER)) return hwnd;
    }
    return nullptr;
}

void OPRoblox::UpdateClientPIDsLoop() {
    for (;;) {
        std::vector<DWORD> newRobloxPIDs = GetProcessIDsByName(L"RobloxPlayerBeta.exe");
        
        {
            std::lock_guard<std::mutex> lock(ClientPIDsMutex);
            ClientPIDs = std::move(newRobloxPIDs);
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(250));
    }
}

void OPRoblox::FocusRobloxWindow() {
    DWORD pid = 0;
    {
        std::lock_guard<std::mutex> lock(ClientPIDsMutex);
        if (ClientPIDs.empty()) return;
        pid = ClientPIDs[0];
    }

    HWND RobloxWindow = FindWindowByPID(pid);
    if (!RobloxWindow) return;
    if (IsIconic(RobloxWindow)) {
        ShowWindow(RobloxWindow, SW_RESTORE);
    }
    
    DWORD self = GetCurrentThreadId();
    HWND current = GetForegroundWindow();
    DWORD other = current ? GetWindowThreadProcessId(current, nullptr) : 0;
    bool attached = other && other != self && AttachThreadInput(self, other, TRUE);
 
    BringWindowToTop(RobloxWindow);
    SetForegroundWindow(RobloxWindow);
 
    if (attached) AttachThreadInput(self, other, FALSE);
}