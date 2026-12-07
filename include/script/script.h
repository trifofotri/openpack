#pragma once

#include <string>
#include <vector>
#include <atomic>

class Script {
public:
    std::string path;

    std::string name;
    std::string description;
    std::string author;

    std::atomic<bool> running;
    
    std::vector<unsigned int> binds;
    bool debounce = false;
    int debounceTimeMS;
    unsigned long long lastTriggerTime; // in ms

    void Run();
};