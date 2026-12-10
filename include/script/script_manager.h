#pragma once

#include <memory>
#include <vector>

#include <script/script.h>
#include <script/api.h>

namespace ScriptManager {
    extern std::vector<std::unique_ptr<Script>> LoadedScripts;

    // void in the vector points to the value of the variable, the first index of the vector sets everything else, gets updated every frame, this is very hacky i know but it works
    struct CommonShared {
        enum OPApi::globalType type;
        std::vector<void*> values;
    };
    extern std::unordered_multimap<std::string, CommonShared> CommonSharedVariables; 
    
    int InstallScript(const std::string& path);
    void UpdateCommonSharedVariables();
    void UpdateCommonSharedVariablesValues(std::vector<void*>* values);
}