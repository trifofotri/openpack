#include "input/linux.h"
#include <input/common.h>
#include <script/script_manager.h>
#include <roblox/roblox.h>
#include <config/config.h>
#include <openpack.h>

#include <spdlog/spdlog.h>
#include <algorithm>
#include <chrono>
#include <iterator>
#include <thread>

std::vector<InputCommon::KeyEventObject> InputCommon::PendingEvents;
std::atomic<bool> InputCommon::Looping;
std::thread InputCommon::MainLoopThread;
std::vector<unsigned int> InputCommon::CurrentlyHeldKeys;
std::vector<unsigned int>* InputCommon::currentlyBindingBinds;
bool InputCommon::Binding = false;

bool allBindsAreHeld(std::vector<unsigned int>* binds) {
    if (binds->empty()) return false;
    for (auto& k : *binds) {
        if (std::find(InputCommon::CurrentlyHeldKeys.begin(), InputCommon::CurrentlyHeldKeys.end(), k) == InputCommon::CurrentlyHeldKeys.end()) return false;
    }
    return true;
}

bool allBindsAreNotHeld(std::vector<unsigned int>* binds) {
    if (binds->empty()) return false;
    for (auto& k : *binds) {
        if (std::find(InputCommon::CurrentlyHeldKeys.begin(), InputCommon::CurrentlyHeldKeys.end(), k) != InputCommon::CurrentlyHeldKeys.end()) return false;
    }
    return true;
}

void InputCommon::MainLoop() {
    if (InputCommon::Initialize() < 0) {
        spdlog::info("Try adding yourself to the input group then logging out and back in with: sudo usermod -aG input $USER");
        spdlog::info("Learn more at https://openpack.gitlab.io/running/linux");
        spdlog::critical("Couldn't initialize input backend. Exiting.");
        std::exit(-1);
    }

    while (InputCommon::Looping) {
        // poll everything, get new event
        InputCommon::PollKeyEvents();

        // update InputCommon::CurrentlyHeldKeys
        for (auto& e : PendingEvents) {
            if (e.etype == KeyEventType::KEY_EVENT_PRESSED) {
                if (std::find(CurrentlyHeldKeys.begin(), CurrentlyHeldKeys.end(), e.key) == CurrentlyHeldKeys.end())
                    CurrentlyHeldKeys.push_back(e.key);
            } else {
                if (Binding) {
                    std::copy(CurrentlyHeldKeys.begin(), CurrentlyHeldKeys.end(), std::back_inserter(*currentlyBindingBinds));
                    InputCommon::Binding = false;
                }
                auto it = std::find(CurrentlyHeldKeys.begin(), CurrentlyHeldKeys.end(), e.key);
                if (it != CurrentlyHeldKeys.end()) CurrentlyHeldKeys.erase(it);
            }
        }
        PendingEvents.clear();

        // update global debounce
        // https://stackoverflow.com/questions/2831841/how-to-get-the-time-in-milliseconds-in-c
        unsigned long long now = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch()
        ).count();

        if (OP::globalDebounce && now - OP::globalLastTriggerTime >= OPConfig::GlobalScriptDebounceMS) {
            OP::globalDebounce = false;
        }
        
        // kill switch
        if (allBindsAreHeld(&OPConfig::KillSwitchBinds)) {
            std::exit(69);
        }

        // run the scripts with the appropriate binds
        for (auto& s : ScriptManager::LoadedScripts) {
            if (s->binds.empty()) continue; // prevents everything from breaking

            if (!OP::globalDebounce && s->debounce && now - s->lastTriggerTime >= s->debounceTimeMS) {
                s->debounce = false;
            }
        
            if (allBindsAreHeld(&s->binds) && !Binding && !OP::globalDebounce && !s->debounce && (OPConfig::MultiThreadedScripts || !s->running)) {
                spdlog::info("Triggering script: {}", s->name);
                s->running = true;
                s->lastTriggerTime = OP::globalLastTriggerTime = now;
                s->debounce = OP::globalDebounce = true;

#ifdef _WIN32
                if (OPConfig::SetForegroundWindowToRoblox) OPRoblox::FocusRobloxWindow();
#endif
                std::thread([&s] {
                    lua_State* _L = s->RunStart();
                    while (!allBindsAreNotHeld(&s->binds)); // wait for all keys to release
                    s->RunFinish(_L);
                    s->running = false;
#ifdef _WIN32
                    if (OPConfig::SetForegroundWindowBack) OPRoblox::FocusOriginalWindow();
#endif
                }).detach();
            }
        }
    }
}

void InputCommon::Bind(std::vector<unsigned int>* binds) {
    InputCommon::CurrentlyHeldKeys.clear();
    InputCommon::Binding = true;
    binds->clear();
    InputCommon::currentlyBindingBinds = binds;
}

// https://learn.microsoft.com/en-us/windows/win32/inputdev/about-keyboard-input
// https://github.com/torvalds/linux/blob/master/include/uapi/linux/input-event-codes.h
std::unordered_map<std::string, InputCommon::CommonKey> InputCommon::KeyList = {
    //-- key str -- linux code -- windows VK -- windows scancode
    {"idk",         {0,             0x00,        0x00}},
    {"1",           {2,             0x31,        0x02}},
    {"2",           {3,             0x32,        0x03}},
    {"3",           {4,             0x33,        0x04}},
    {"4",           {5,             0x34,        0x05}},
    {"5",           {6,             0x35,        0x06}},
    {"6",           {7,             0x36,        0x07}},
    {"7",           {8,             0x37,        0x08}},
    {"8",           {9,             0x38,        0x09}},
    {"9",           {10,            0x39,        0x0A}},
    {"0",           {11,            0x30,        0x0B}},

    {"A",           {30,            0x41,        0x1E}},
    {"B",           {48,            0x42,        0x30}},
    {"C",           {46,            0x43,        0x2E}},
    {"D",           {32,            0x44,        0x20}},
    {"E",           {18,            0x45,        0x12}},
    {"F",           {33,            0x46,        0x21}},
    {"G",           {34,            0x47,        0x22}},
    {"H",           {35,            0x48,        0x23}},
    {"I",           {23,            0x49,        0x17}},
    {"J",           {36,            0x4A,        0x24}},
    {"K",           {37,            0x4B,        0x25}},
    {"L",           {38,            0x4C,        0x26}},
    {"M",           {50,            0x4D,        0x32}},
    {"N",           {49,            0x4E,        0x31}},
    {"O",           {24,            0x4F,        0x18}},
    {"P",           {25,            0x50,        0x19}},
    {"Q",           {16,            0x51,        0x10}},
    {"R",           {19,            0x52,        0x13}},
    {"S",           {31,            0x53,        0x1F}},
    {"T",           {20,            0x54,        0x14}},
    {"U",           {22,            0x55,        0x16}},
    {"V",           {47,            0x56,        0x2F}},
    {"W",           {17,            0x57,        0x11}},
    {"X",           {45,            0x58,        0x2D}},
    {"Y",           {21,            0x59,        0x15}},
    {"Z",           {44,            0x5A,        0x2C}},

    {"F1",          {59,            0x70,        0x3B}},
    {"F2",          {60,            0x71,        0x3C}},
    {"F3",          {61,            0x72,        0x3D}},
    {"F4",          {62,            0x73,        0x3E}},
    {"F5",          {63,            0x74,        0x3F}},
    {"F6",          {64,            0x75,        0x40}},
    {"F7",          {65,            0x76,        0x41}},
    {"F8",          {66,            0x77,        0x42}},
    {"F9",          {67,            0x78,        0x43}},
    {"F10",         {68,            0x79,        0x44}},
    {"F11",         {87,            0x7A,        0x57}},
    {"F12",         {88,            0x7B,        0x58}},

    {"LShift",      {42,            0xA0,        0x2A}},
    {"RShift",      {54,            0xA1,        0x36}},
    {"LCtrl",       {29,            0xA2,        0x1D}},
    {"RCtrl",       {97,            0xA3,        0xE01D}},
    {"LAlt",        {56,            0xA4,        0x38}},
    {"RAlt",        {100,           0xA5,        0xE038}},
    {"LSuper",      {125,           0x5B,        0xE05B}},
    {"RSuper",      {126,           0x5C,        0xE05C}},
    {"Menu",        {127,           0x5D,        0xE05D}},

    {"Escape",      {1,             0x1B,        0x01}},
    {"Tab",         {15,            0x09,        0x0F}},
    {"CapsLock",    {58,            0x14,        0x3A}},
    {"Space",       {57,            0x20,        0x39}},
    {"Enter",       {28,            0x0D,        0x1C}},
    {"Backspace",   {14,            0x08,        0x0E}},
    {"Insert",      {110,           0x2D,        0xE052}},
    {"Delete",      {111,           0x2E,        0xE053}},

    {"Home",        {102,           0x24,        0xE047}},
    {"End",         {107,           0x23,        0xE04F}},
    {"PageUp",      {104,           0x21,        0xE049}},
    {"PageDown",    {109,           0x22,        0xE051}},
    {"Up",          {103,           0x26,        0xE048}},
    {"Down",        {108,           0x28,        0xE050}},
    {"Left",        {105,           0x25,        0xE04B}},
    {"Right",       {106,           0x27,        0xE04D}},
    {"PrintScreen", {99,            0x2C,        0xE037}},
    {"ScrollLock",  {70,            0x91,        0x46}},
    {"Pause",       {119,           0x13,        0x00}},

    {"-",           {12,            0xBD,        0x0C}},
    {"=",           {13,            0xBB,        0x0D}},
    {"[",           {26,            0xDB,        0x1A}},
    {"]",           {27,            0xDD,        0x1B}},
    {"\\",          {43,            0xDC,        0x2B}},
    {";",           {39,            0xBA,        0x27}},
    {"'",           {40,            0xDE,        0x28}},
    {"`",           {41,            0xC0,        0x29}},
    {",",           {51,            0xBC,        0x33}},
    {".",           {52,            0xBE,        0x34}},
    {"/",           {53,            0xBF,        0x35}},

    // numpad
    {"NumLock",     {69,            0x90,        0x45}},
    {"Numpad0",     {82,            0x60,        0x52}},
    {"Numpad1",     {79,            0x61,        0x4F}},
    {"Numpad2",     {80,            0x62,        0x50}},
    {"Numpad3",     {81,            0x63,        0x51}},
    {"Numpad4",     {75,            0x64,        0x4B}},
    {"Numpad5",     {76,            0x65,        0x4C}},
    {"Numpad6",     {77,            0x66,        0x4D}},
    {"Numpad7",     {71,            0x67,        0x47}},
    {"Numpad8",     {72,            0x68,        0x48}},
    {"Numpad9",     {73,            0x69,        0x49}},
    {"Numpad*",     {55,            0x6A,        0x37}},
    {"Numpad+",     {78,            0x6B,        0x4E}},
    {"Numpad-",     {74,            0x6D,        0x4A}},
    {"Numpad.",     {83,            0x6E,        0x53}},
    {"Numpad/",     {98,            0x6F,        0xE035}},
    {"NumpadEnter", {96,            0x0D,        0xE01C}},

    {"Mouse1",      {272,           0x01,        0x00}},
    {"Mouse2",      {273,           0x02,        0x00}},
    {"Mouse3",      {274,           0x04,        0x00}},
    {"Mouse4",      {275,           0x05,        0x00}},
    {"Mouse5",      {276,           0x06,        0x00}}
};

const std::string InputCommon::kToString(unsigned int tk) {
    for (auto k : InputCommon::KeyList) {
#ifdef _WIN32
        if (k.second.kWindows == tk) return k.first;
#endif
#ifdef __unix__
        if (k.second.kLinux == tk) return k.first;
#endif
    }
    return "unknown key";
}

const std::string InputCommon::bindsToString(std::vector<unsigned int> binds) {
    if (binds.empty()) return "No bind(s).";
    std::string s = "";
    for (auto k : binds) {
        if (k != binds.back()) {
            s = s + InputCommon::kToString(k) + " + ";
        } else {
            s = s + InputCommon::kToString(k);
        }
    }
    return s;
}

void InputCommon::InputSequence(const std::string &seq, int hold, int delay) {
    for (char c : seq) {
        InputCommon::HoldKey(std::string(1, c));
        std::this_thread::sleep_for(std::chrono::milliseconds(hold));
        InputCommon::ReleaseKey(std::string(1, c));
        std::this_thread::sleep_for(std::chrono::milliseconds(delay));
    }
}

// bad
void InputCommon::Type(const std::string &str, int hold, int delay) {
    for (char c : str) {
#ifdef __linux__
        uint32_t result = InputCommon::XKBConvertKey(InputCommon::KeyList[std::string(1, c)].kLinux);
        if (result == 0) result = InputCommon::KeyList[std::string(1, c)].kLinux;
#elif _WIN32
        uint32_t result = InputCommon::KeyList[std::string(1, c)].kWindowsScan;
#endif
        InputCommon::HoldKey(kToString(result));
        std::this_thread::sleep_for(std::chrono::milliseconds(hold));
        InputCommon::ReleaseKey(kToString(result));
        std::this_thread::sleep_for(std::chrono::milliseconds(delay));
    }
}