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

// https://learn.microsoft.com/en-us/windows/win32/inputdev/virtual-key-codes
// https://github.com/torvalds/linux/blob/master/include/uapi/linux/input-event-codes.h
std::unordered_map<std::string, InputCommon::CommonKey> InputCommon::KeyList = {
    //-- key str -- linux code -- windows code
    {"1",           {2,             0x31}},
    {"2",           {3,             0x32}},
    {"3",           {4,             0x33}},
    {"4",           {5,             0x34}},
    {"5",           {6,             0x35}},
    {"6",           {7,             0x36}},
    {"7",           {8,             0x37}},
    {"8",           {9,             0x38}},
    {"9",           {10,            0x39}},
    {"0",           {11,            0x30}},

    {"A",           {30,            0x41}},
    {"B",           {48,            0x42}},
    {"C",           {46,            0x43}},
    {"D",           {32,            0x44}},
    {"E",           {18,            0x45}},
    {"F",           {33,            0x46}},
    {"G",           {34,            0x47}},
    {"H",           {35,            0x48}},
    {"I",           {23,            0x49}},
    {"J",           {36,            0x4A}},
    {"K",           {37,            0x4B}},
    {"L",           {38,            0x4C}},
    {"M",           {50,            0x4D}},
    {"N",           {49,            0x4E}},
    {"O",           {24,            0x4F}},
    {"P",           {25,            0x50}},
    {"Q",           {16,            0x51}},
    {"R",           {19,            0x52}},
    {"S",           {31,            0x53}},
    {"T",           {20,            0x54}},
    {"U",           {22,            0x55}},
    {"V",           {47,            0x56}},
    {"W",           {17,            0x57}},
    {"X",           {45,            0x58}},
    {"Y",           {21,            0x59}},
    {"Z",           {44,            0x5A}},

    {"F1",          {59,            0x70}},
    {"F2",          {60,            0x71}},
    {"F3",          {61,            0x72}},
    {"F4",          {62,            0x73}},
    {"F5",          {63,            0x74}},
    {"F6",          {64,            0x75}},
    {"F7",          {65,            0x76}},
    {"F8",          {66,            0x77}},
    {"F9",          {67,            0x78}},
    {"F10",         {68,            0x79}},
    {"F11",         {87,            0x7A}},
    {"F12",         {88,            0x7B}},

    {"LShift",      {42,            0xA0}},
    {"RShift",      {54,            0xA1}},
    {"LCtrl",       {29,            0xA2}},
    {"RCtrl",       {97,            0xA3}},
    {"LAlt",        {56,            0xA4}},
    {"RAlt",        {100,           0xA5}},
    {"LSuper",      {125,           0x5B}},
    {"RSuper",      {126,           0x5C}},
    {"Menu",        {127,           0x5D}},

    {"Escape",      {1,             0x1B}},
    {"Tab",         {15,            0x09}},
    {"CapsLock",    {58,            0x14}},
    {"Space",       {57,            0x20}},
    {"Enter",       {28,            0x0D}},
    {"Backspace",   {14,            0x08}},
    {"Insert",      {110,           0x2D}},
    {"Delete",      {111,           0x2E}},

    {"Home",        {102,           0x24}},
    {"End",         {107,           0x23}},
    {"PageUp",      {104,           0x21}},
    {"PageDown",    {109,           0x22}},
    {"Up",          {103,           0x26}},
    {"Down",        {108,           0x28}},
    {"Left",        {105,           0x25}},
    {"Right",       {106,           0x27}},
    {"PrintScreen", {99,            0x2C}},
    {"ScrollLock",  {70,            0x91}},
    {"Pause",       {119,           0x13}},

    {"-",           {12,            0xBD}},
    {"=",           {13,            0xBB}},
    {"[",           {26,            0xDB}},
    {"]",           {27,            0xDD}},
    {"\\",          {43,            0xDC}},
    {";",           {39,            0xBA}},
    {"'",           {40,            0xDE}},
    {"`",           {41,            0xC0}},
    {",",           {51,            0xBC}},
    {".",           {52,            0xBE}},
    {"/",           {53,            0xBF}},

    // numpad
    {"NumLock",     {69,            0x90}},
    {"Numpad0",     {82,            0x60}},
    {"Numpad1",     {79,            0x61}},
    {"Numpad2",     {80,            0x62}},
    {"Numpad3",     {81,            0x63}},
    {"Numpad4",     {75,            0x64}},
    {"Numpad5",     {76,            0x65}},
    {"Numpad6",     {77,            0x66}},
    {"Numpad7",     {71,            0x67}},
    {"Numpad8",     {72,            0x68}},
    {"Numpad9",     {73,            0x69}},
    {"Numpad*",     {55,            0x6A}},
    {"Numpad+",     {78,            0x6B}},
    {"Numpad-",     {74,            0x6D}},
    {"Numpad.",     {83,            0x6E}},
    {"Numpad/",     {98,            0x6F}},
    {"NumpadEnter", {96,            0x0D}},

    {"Mouse1",      {272,           0x01}}, 
    {"Mouse2",      {273,           0x02}},
    {"Mouse3",      {274,           0x04}},
    {"Mouse4",      {275,           0x05}}, 
    {"Mouse5",      {276,           0x06}}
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