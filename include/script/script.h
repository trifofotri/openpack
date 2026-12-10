#pragma once

#include <script/api.h>
#include <string>
#include <unordered_map>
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

    std::unordered_map<std::string, enum OPApi::globalType> shared;
    std::unordered_map<std::string, void*> shared_values; // big hack 
    void Run();
};