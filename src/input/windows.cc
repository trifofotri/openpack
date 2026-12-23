#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <input/common.h>

#include <spdlog/spdlog.h>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>

typedef unsigned __int64 QWORD; // i couldn't figure out what to include for this

// https://learn.microsoft.com/en-us/windows/win32/multimedia/max
#define max(a, b)  (((a) > (b)) ? (a) : (b))
// i'm stupid and i've never touched windows api so i know everything here could've been done a lot better but meh

// code from https://learn.microsoft.com/en-us/windows/win32/inputdev/using-raw-input

static UINT  g_bufferSize = 64 * sizeof(RAWINPUT);
static void* g_pBuffer = malloc(g_bufferSize);
static HWND g_hwnd = NULL;

static uint64_t NowUsec() {
    static const LARGE_INTEGER freq = [] {
        LARGE_INTEGER f;
        QueryPerformanceFrequency(&f);
        return f;
    }();
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    return (uint64_t)(now.QuadPart / freq.QuadPart) * 1000000ULL + (uint64_t)(now.QuadPart % freq.QuadPart) * 1000000ULL / (uint64_t)freq.QuadPart;
}

static USHORT ResolveVKey(const RAWKEYBOARD* kb) {
    const bool e0 = (kb->Flags & RI_KEY_E0) != 0;
    switch (kb->VKey) {
        case VK_SHIFT: return (USHORT)MapVirtualKeyW(kb->MakeCode, MAPVK_VSC_TO_VK_EX);
        case VK_CONTROL: return e0 ? VK_RCONTROL : VK_LCONTROL;
        case VK_MENU: return e0 ? VK_RMENU  : VK_LMENU;
        default: return kb->VKey;
    }
}

static void EmitKeyEvent(USHORT vk, bool pressed, uint64_t timeUsec) {
    InputCommon::PendingEvents.push_back({
        vk,
        pressed ? InputCommon::KeyEventType::KEY_EVENT_PRESSED : InputCommon::KeyEventType::KEY_EVENT_RELEASED,
        timeUsec
    });
}

struct MouseButtonFlags {
    USHORT down;
    USHORT up;
    USHORT vk;
};

static const MouseButtonFlags kMouseButtons[] = {
    { RI_MOUSE_LEFT_BUTTON_DOWN, RI_MOUSE_LEFT_BUTTON_UP, VK_LBUTTON  },
    { RI_MOUSE_RIGHT_BUTTON_DOWN, RI_MOUSE_RIGHT_BUTTON_UP, VK_RBUTTON  },
    { RI_MOUSE_MIDDLE_BUTTON_DOWN, RI_MOUSE_MIDDLE_BUTTON_UP, VK_MBUTTON  },
    { RI_MOUSE_BUTTON_4_DOWN, RI_MOUSE_BUTTON_4_UP, VK_XBUTTON1 },
    { RI_MOUSE_BUTTON_5_DOWN, RI_MOUSE_BUTTON_5_UP, VK_XBUTTON2 },
};

static void ProcessInput(const RAWINPUT* input) {
    const uint64_t now = NowUsec();
 
    if (input->header.dwType == RIM_TYPEKEYBOARD) {
        const RAWKEYBOARD* kb = &input->data.keyboard;

        if (kb->VKey == 0xFF) return;
 
        const bool pressed = (kb->Flags & RI_KEY_BREAK) == 0;
        EmitKeyEvent(ResolveVKey(kb), pressed, now);

    } else if (input->header.dwType == RIM_TYPEMOUSE) {
        const RAWMOUSE* mouse = &input->data.mouse;
 
        for (const auto& b : kMouseButtons) {
            if (mouse->usButtonFlags & b.down) EmitKeyEvent(b.vk, true,  now);
            if (mouse->usButtonFlags & b.up) EmitKeyEvent(b.vk, false, now);
        }

    }
}

void DrainRawInputQueue(void) {
    for (;;)
    {
        UINT bufferSize = g_bufferSize;
        UINT count = GetRawInputBuffer((RAWINPUT*)g_pBuffer, &bufferSize, sizeof(RAWINPUTHEADER));

        if (count == 0)
            break;

        if (count == (UINT)-1)
        {
            /* Buffer too small — grow and retry. */
            g_bufferSize = max(bufferSize, g_bufferSize * 2);
            g_pBuffer = realloc(g_pBuffer, g_bufferSize);
            if (g_pBuffer == NULL)
                break;
            continue;
        }

        {
            RAWINPUT* ri = (RAWINPUT*)g_pBuffer;
            UINT i;
            for (i = 0; i < count; ++i, ri = NEXTRAWINPUTBLOCK(ri))
                ProcessInput(ri);
        }
        /* Do not break — there may be more events in the queue. */
    }
}

int InputCommon::Initialize() {
    g_pBuffer = malloc(g_bufferSize);

    WNDCLASSW wc = {};
    wc.lpfnWndProc = DefWindowProcW;
    wc.hInstance  = GetModuleHandleW(NULL);
    wc.lpszClassName = L"RawInputSink";
    RegisterClassW(&wc);
    g_hwnd = CreateWindowExW(0, wc.lpszClassName, L"", 0, 0, 0, 0, 0, HWND_MESSAGE, NULL, wc.hInstance, NULL);

    RAWINPUTDEVICE Rid[2];
    Rid[0] = { 0x01, 0x02, RIDEV_INPUTSINK, g_hwnd }; // mouse
    Rid[1] = { 0x01, 0x06, RIDEV_INPUTSINK, g_hwnd }; // keyboard

    if (!RegisterRawInputDevices(Rid, 2, sizeof(Rid[0])))
        spdlog::error("Windows input backend: Raw input registration failed: {}", GetLastError());
    return 0;
}

int InputCommon::PollKeyEvents() {
    MSG msg;
    while (PeekMessageW(&msg, NULL, 0, WM_INPUT - 1, PM_REMOVE) || PeekMessageW(&msg, NULL, WM_INPUT + 1, 0xFFFF, PM_REMOVE)) {
        switch (msg.message) {
            case WM_QUIT: {
                InputCommon::Looping = false;
                break;
            }
            case WM_INPUT: {
                /* Phase 1: read the event carried by this WM_INPUT message. */
                UINT bufferSize = g_bufferSize;
                if (GetRawInputData((HRAWINPUT)msg.lParam, RID_INPUT, g_pBuffer, &bufferSize, sizeof(RAWINPUTHEADER)) != (UINT)-1)
                {
                    ProcessInput((RAWINPUT*)g_pBuffer);
                }

                /* Phase 2 (optional): drain any additional events that accumulated in the queue since this message was posted.
                * Recommended for high-frequency devices such as mice at 1000Hz. */
                DrainRawInputQueue();
            }
        }

        DispatchMessageW(&msg);
    }

    DrainRawInputQueue();
    return 0;
}

// https://learn.microsoft.com/en-us/windows/win32/inputdev/about-keyboard-input
static void SendKey(const std::string &k, bool up) {
    auto it = InputCommon::KeyList.find(k);
    if (it == InputCommon::KeyList.end()) return;

    int lk = it->second.kLinux;
    WORD sc = (WORD)it->second.kWindowsScan;
    INPUT in = {};

    if (lk >= 272 && lk <= 276) {               // mouse buttons
        in.type = INPUT_MOUSE;
        switch (lk) {
            case 272:
                in.mi.dwFlags = up ? MOUSEEVENTF_LEFTUP : MOUSEEVENTF_LEFTDOWN;
                break;
            case 273:
                in.mi.dwFlags = up ? MOUSEEVENTF_RIGHTUP : MOUSEEVENTF_RIGHTDOWN;
                break;
            case 274:
                in.mi.dwFlags = up ? MOUSEEVENTF_MIDDLEUP : MOUSEEVENTF_MIDDLEDOWN;
                break;
            default:
                in.mi.dwFlags = up ? MOUSEEVENTF_XUP : MOUSEEVENTF_XDOWN;
                in.mi.mouseData = (lk == 275) ? XBUTTON1 : XBUTTON2;
        }
        SendInput(1, &in, sizeof(INPUT));
        return;
    }

    if (sc == 0x0) return;

    in.type = INPUT_KEYBOARD;
    in.ki.wScan = sc & 0xFF;
    in.ki.dwFlags = KEYEVENTF_SCANCODE;
    if ((sc & 0xFF00) == 0xE000) in.ki.dwFlags |= KEYEVENTF_EXTENDEDKEY;
    if (up) in.ki.dwFlags |= KEYEVENTF_KEYUP;

    SendInput(1, &in, sizeof(INPUT));
}

void InputCommon::HoldKey(const std::string &k) {
    SendKey(k, false);
}

void InputCommon::ReleaseKey(const std::string &k) {
    SendKey(k, true);
}

void InputCommon::MoveMouse(int rx, int ry) {
    INPUT input = {0};
	input.type = INPUT_MOUSE;
	input.mi.dx = rx;
	input.mi.dy = ry;
	input.mi.dwFlags = MOUSEEVENTF_MOVE;

	SendInput(1, &input, sizeof(INPUT));
}

void InputCommon::MoveMouseAbs(int ax, int ay) {
    SetCursorPos(ax, ay);
}