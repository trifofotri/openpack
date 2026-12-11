#include <input/common.h>
#include <script/script_manager.h>
#include <config/config.h>
#include <openpack.h>

#include <spdlog/spdlog.h>
#include <algorithm>
#include <chrono>
#include <iterator>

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

void InputCommon::MainLoop() {
    if (InputCommon::Initialize() < 0) {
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

            if (!s->running && !OP::globalDebounce && s->debounce && now - s->lastTriggerTime >= s->debounceTimeMS) {
                s->debounce = false;
            }
        
            if (allBindsAreHeld(&s->binds) && !Binding && !OP::globalDebounce && !s->debounce && !s->running) {
                spdlog::info("Triggering script: {}", s->name);
                s->running = true; // hack i think
                std::thread st(&Script::Run, s.get());
                st.detach();
                OP::globalLastTriggerTime = now;
                s->lastTriggerTime = now;
                OP::globalDebounce = true;
                s->debounce = true;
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
    //-- key str -- linux code --windows code
    {"1",           {2,             0x02}},
    {"2",           {3,             0x03}},
    {"3",           {4,             0x04}},
    {"4",           {5,             0x05}},
    {"5",           {6,             0x06}},
    {"6",           {7,             0x07}},
    {"7",           {8,             0x08}},
    {"8",           {9,             0x09}},
    {"9",           {10,            0x0A}},
    {"0",           {11,            0x0B}},

    {"A",           {30,            0x1E}},
    {"B",           {48,            0x30}},
    {"C",           {46,            0x2E}},
    {"D",           {32,            0x20}},
    {"E",           {18,            0x12}},
    {"F",           {33,            0x21}},
    {"G",           {34,            0x22}},
    {"H",           {35,            0x23}},
    {"I",           {23,            0x17}},
    {"J",           {36,            0x24}},
    {"K",           {37,            0x25}},
    {"L",           {38,            0x26}},
    {"M",           {50,            0x32}},
    {"N",           {49,            0x31}},
    {"O",           {24,            0x18}},
    {"P",           {25,            0x19}},
    {"Q",           {16,            0x10}},
    {"R",           {19,            0x13}},
    {"S",           {31,            0x1F}},
    {"T",           {20,            0x14}},
    {"U",           {22,            0x16}},
    {"V",           {47,            0x2F}},
    {"W",           {17,            0x11}},
    {"X",           {45,            0x2D}},
    {"Y",           {21,            0x15}},
    {"Z",           {44,            0x2C}},

    {"F1",          {59,            0x3B}},
    {"F2",          {60,            0x3C}},
    {"F3",          {61,            0x3D}},
    {"F4",          {62,            0x3E}},
    {"F5",          {63,            0x3F}},
    {"F6",          {64,            0x40}},
    {"F7",          {65,            0x41}},
    {"F8",          {66,            0x42}},
    {"F9",          {67,            0x43}},
    {"F10",         {68,            0x44}},
    {"F11",         {87,            0x57}},
    {"F12",         {88,            0x58}},

    {"LShift",      {42,            0x2A}},
    {"RShift",      {54,            0x36}},
    {"LCtrl",       {29,            0x1D}},
    {"RCtrl",       {97,            0xE01D}},
    {"LAlt",        {56,            0x38}},
    {"RAlt",        {100,           0xE038}},
    {"LSuper",      {125,           0xE05B}},
    {"RSuper",      {126,           0xE05C}},
    {"Menu",        {127,           0xE05D}},

    {"Escape",      {1,             0x01}},
    {"Tab",         {15,            0x0F}},
    {"CapsLock",    {58,            0x3A}},
    {"Space",       {57,            0x39}},
    {"Enter",       {28,            0x1C}},
    {"Backspace",   {14,            0x0E}},
    {"Insert",      {110,           0xE052}},
    {"Delete",      {111,           0xE053}},

    {"Home",        {102,           0xE047}},
    {"End",         {107,           0xE04F}},
    {"PageUp",      {104,           0xE049}},
    {"PageDown",    {109,           0xE051}},
    {"Up",          {103,           0xE048}},
    {"Down",        {108,           0xE050}},
    {"Left",        {105,           0xE04B}},
    {"Right",       {106,           0xE04D}},
    {"PrintScreen", {99,            0xE037}},
    {"ScrollLock",  {70,            0x46}},
    {"Pause",       {119,           0x00}},

    {"-",           {12,            0x0C}},
    {"=",           {13,            0x0D}},
    {"[",           {26,            0x1A}},
    {"]",           {27,            0x1B}},
    {"\\",          {43,            0x2B}},
    {";",           {39,            0x27}},
    {"'",           {40,            0x28}},
    {"`",           {41,            0x29}},
    {",",           {51,            0x33}},
    {".",           {52,            0x34}},
    {"/",           {53,            0x35}},

    // numpad
    {"NumLock",     {69,            0x45}},
    {"Numpad0",     {82,            0x52}},
    {"Numpad1",     {79,            0x4F}},
    {"Numpad2",     {80,            0x50}},
    {"Numpad3",     {81,            0x51}},
    {"Numpad4",     {75,            0x4B}},
    {"Numpad5",     {76,            0x4C}},
    {"Numpad6",     {77,            0x4D}},
    {"Numpad7",     {71,            0x47}},
    {"Numpad8",     {72,            0x48}},
    {"Numpad9",     {73,            0x49}},
    {"Numpad*",     {55,            0x37}},
    {"Numpad+",     {78,            0x4E}},
    {"Numpad-",     {74,            0x4A}},
    {"Numpad.",     {83,            0x53}},
    {"Numpad/",     {98,            0xE035}},
    {"NumpadEnter", {96,            0xE01C}},

    {"Mouse1",      {272,           0x01}},   // VK_LBUTTON
    {"Mouse2",      {273,           0x02}},   // VK_RBUTTON
    {"Mouse3",      {274,           0x04}},   // VK_MBUTTON
    {"Mouse4",      {275,           0x05}},   // VK_XBUTTON1
    {"Mouse5",      {276,           0x06}}    // VK_XBUTTON2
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