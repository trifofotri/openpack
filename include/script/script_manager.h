#pragma once

#include <memory>
#include <vector>

#include <script/script.h>

namespace ScriptManager {
    extern std::vector<std::unique_ptr<Script>> LoadedScripts;

    int InstallScript(const std::string& path);
}