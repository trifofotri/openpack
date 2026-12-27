#pragma once

#include <string>
#include <atomic>
#include <thread>
#include <unordered_map>
#include <vector>

namespace InputCommon {
    enum KeyEventType {
        KEY_EVENT_UNKNOWN,
        KEY_EVENT_PRESSED,
        KEY_EVENT_RELEASED
    };
    
    struct KeyEventObject {
        unsigned int key;
        enum KeyEventType etype;
        unsigned long long etime; // in microseconds
    };

    extern std::vector<KeyEventObject> PendingEvents;
    extern std::vector<unsigned int> CurrentlyHeldKeys;

    int Initialize();
    int PollKeyEvents();
    
    void Bind(std::vector<unsigned int>* binds);
    extern bool Binding;
    extern std::vector<unsigned int>* currentlyBindingBinds; // grr

    extern std::atomic<bool> Looping;
    void MainLoop();
    extern std::thread MainLoopThread;

    struct CommonKey {
        unsigned int kLinux;
        unsigned int kWindows;
        unsigned int kWindowsScan;
    };
    extern std::unordered_map<std::string, CommonKey> KeyList;

    const std::string kToString(unsigned int tk);
    const std::string bindsToString(std::vector<unsigned int> binds);

    void HoldKey(const std::string& k);
    void ReleaseKey(const std::string& k);
    void MoveMouse(int rx, int ry);
    void MoveMouseAbs(int ax, int ay);
    void InputSequence(const std::string& seq, int hold, int delay);
    void Type(const std::string& str, int hold, int delay);
}