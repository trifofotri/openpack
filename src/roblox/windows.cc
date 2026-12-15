#include <chrono>
#include <roblox/roblox.h>
#include <thread>
#include <tlhelp32.h> // GetProcessIDsByName

std::vector<DWORD> OPRoblox::ClientPIDs;
std::mutex OPRoblox::ClientPIDsMutex;

static HWND OldWindowHWND;

static HWND FindWindowByPID(DWORD pid) {
    HWND hwnd = nullptr;
    while ((hwnd = FindWindowExW(nullptr, hwnd, nullptr, nullptr))) {
        DWORD owner = 0;
        GetWindowThreadProcessId(hwnd, &owner);
        if (owner == pid && IsWindowVisible(hwnd) && !GetWindow(hwnd, GW_OWNER)) return hwnd;
    }
    return nullptr;
}

static std::vector<DWORD> GetProcessIDsByName(const wchar_t* name) {
    std::vector<DWORD> pids;

    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) return pids;

    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof(entry);

    if (Process32FirstW(snapshot, &entry)) {
        do {
            if (_wcsicmp(entry.szExeFile, name) == 0) pids.push_back(entry.th32ProcessID);
        } while (Process32NextW(snapshot, &entry));
    }

    CloseHandle(snapshot);
    return pids;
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

static void FocusWindow(HWND window) {
    if (!window || !IsWindow(window)) return;
    if (IsIconic(window)) ShowWindow(window, SW_RESTORE);

    DWORD self = GetCurrentThreadId();
    HWND current = GetForegroundWindow();
    DWORD other = current ? GetWindowThreadProcessId(current, nullptr) : 0;
    bool attached = other && other != self && AttachThreadInput(self, other, TRUE);

    BringWindowToTop(window);
    SetForegroundWindow(window);

    if (attached) AttachThreadInput(self, other, FALSE);
}

void OPRoblox::FocusRobloxWindow() {
    std::vector<DWORD> pids;
    {
        std::lock_guard<std::mutex> lock(ClientPIDsMutex);
        pids = ClientPIDs;
    }

    HWND roblox = nullptr;
    for (DWORD pid : pids) {
        roblox = FindWindowByPID(pid);
        if (roblox) {
            break;
        }
    }
    if (!roblox) return;

    HWND current = GetForegroundWindow();
    if (current == roblox) return;

    OldWindowHWND = current;
    FocusWindow(roblox);
}

void OPRoblox::FocusOriginalWindow() {
    HWND old = OldWindowHWND;
    OldWindowHWND = nullptr;
    FocusWindow(old);
}