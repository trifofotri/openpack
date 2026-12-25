#pragma once

#include <script/api.h>
#include <string>
#include <unordered_map>
#include <vector>
#include <atomic>

struct SharedVariable {
    enum OPApi::globalType type;
    void* value; // big hack
};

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

    std::unordered_map<std::string, SharedVariable> shared_variables; 
    lua_State* RunStart();
    void RunFinish(lua_State* L);
};