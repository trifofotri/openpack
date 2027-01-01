#include <config/config.h>
#include <cstring>
#include <script/script_manager.h>
#include <roblox/roblox.h>
#include <cstdio>

#include <spdlog/spdlog.h>
#include <cJSON.h>

int OPConfig::GlobalScriptDebounceMS = 2000;
bool OPConfig::MultiThreadedScripts = false;
std::vector<unsigned int> OPConfig::KillSwitchBinds;
int OPConfig::MonitorIndex = 0;
char OPConfig::AgnosticRobloxProcessName[64];
std::vector<unsigned long long> OPConfig::AgnosticRobloxPIDs;
enum OPRoblox::AgnosticRobloxProcessType OPConfig::AgnosticRobloxProcessType;

// linux only
#ifdef __linux__
    bool OPConfig::PreventRecursion = false;
    int OPConfig::ClipboardMethod = 0;
#endif

// stuff that's windows-only
#ifdef _WIN32
    bool OPConfig::SetForegroundWindowToRoblox = false;
    bool OPConfig::SetForegroundWindowBack = false;
#endif

static void SavePlatformDependent(cJSON* j) {
#ifdef __linux__
    cJSON_AddBoolToObject(j, "PreventRecursion", OPConfig::PreventRecursion);
    cJSON_AddNumberToObject(j, "ClipboardMethod", OPConfig::ClipboardMethod);
#elif _WIN32
    cJSON_AddBoolToObject(j, "SetForegroundWindowToRoblox", OPConfig::SetForegroundWindowToRoblox);
    cJSON_AddBoolToObject(j, "SetForegroundWindowBack", OPConfig::SetForegroundWindowBack);
#endif
}

static void LoadPlatformDependent(cJSON* j) {
#ifdef __linux__
    cJSON* prevent_recursion = cJSON_GetObjectItemCaseSensitive(j, "PreventRecursion");
    OPConfig::PreventRecursion = cJSON_IsBool(prevent_recursion) ? prevent_recursion->valueint : 0;

    cJSON* set_foreground_window_back = cJSON_GetObjectItemCaseSensitive(j, "ClipboardMethod");
    OPConfig::ClipboardMethod = cJSON_IsNumber(set_foreground_window_back) ? set_foreground_window_back->valueint : 0;
#elif _WIN32
    cJSON* set_foreground_window_to_roblox = cJSON_GetObjectItemCaseSensitive(j, "SetForegroundWindowToRoblox");
    OPConfig::SetForegroundWindowToRoblox = cJSON_IsBool(set_foreground_window_to_roblox) ? set_foreground_window_to_roblox->valueint : 0;


    cJSON* set_foreground_window_back = cJSON_GetObjectItemCaseSensitive(j, "SetForegroundWindowBack");
    OPConfig::SetForegroundWindowBack = cJSON_IsBool(set_foreground_window_back) ? set_foreground_window_back->valueint : 0;
#endif
} 

void OPConfig::SaveToFile() {
    cJSON *json = cJSON_CreateObject();

    cJSON* settings = cJSON_AddObjectToObject(json, "Settings");
    cJSON_AddNumberToObject(settings, "GlobalScriptDebounceMS", OPConfig::GlobalScriptDebounceMS);
    cJSON_AddBoolToObject(settings, "MultiThreadedScripts", OPConfig::MultiThreadedScripts);
    cJSON_AddNumberToObject(settings, "AgnosticRobloxProcessType", OPConfig::AgnosticRobloxProcessType);
    cJSON_AddStringToObject(settings, "AgnosticRobloxProcessName", OPConfig::AgnosticRobloxProcessName);

    cJSON* killswitch_binds = cJSON_AddArrayToObject(settings, "KillSwitchBinds");
    for (auto& k : OPConfig::KillSwitchBinds) {
        cJSON_AddItemToArray(killswitch_binds, cJSON_CreateNumber(k));
    }
    
    // platform dependent settings
    cJSON* platform = cJSON_AddObjectToObject(settings, "Platform");
    SavePlatformDependent(platform);

    cJSON* scripts = cJSON_AddObjectToObject(json, "Scripts");
    for (auto& s : ScriptManager::LoadedScripts) {
        cJSON* script_json = cJSON_AddObjectToObject(scripts, s->path.c_str());
        cJSON_AddStringToObject(script_json, "path", s->path.c_str());

        cJSON* script_binds = cJSON_AddArrayToObject(script_json, "Binds");
        for (auto& k : s->binds) {
            cJSON_AddItemToArray(script_binds, cJSON_CreateNumber(k));
        }
    }

    char *json_str = cJSON_Print(json);
    FILE *fp = std::fopen(OPConfig::ConfigFilePath, "w");
    if (fp == NULL) {
        spdlog::error("OPConfig: Unable to open config file.\n");
        return;
    }

    std::fputs(json_str, fp);
    std::fclose(fp);

    cJSON_free(json_str);
    cJSON_Delete(json);

    spdlog::info("OPConfig: Saved config to file.");
}

void OPConfig::LoadFromFile() {
    std::FILE *fp = std::fopen(OPConfig::ConfigFilePath, "r");
    if (fp == NULL) {
        spdlog::error("OPConfig: Unable to open config file. It's probably first time running openpack.\n");
        return;
    }

    std::fseek(fp, 0L, SEEK_END);
    size_t fsz = std::ftell(fp);
    std::rewind(fp);

    char* buf = (char *) std::malloc(fsz);
    std::fread(buf, fsz, 1L, fp);

    std::fclose(fp);

    cJSON *json = cJSON_Parse(buf);
    if (json == NULL) {
        const char *error_ptr = cJSON_GetErrorPtr();
        if (error_ptr != NULL) {
            spdlog::error("OPConfig: Error while parsing json: %s\n", error_ptr);
        }
        cJSON_Delete(json);
        return;
    }

    cJSON* settings = cJSON_GetObjectItemCaseSensitive(json, "Settings");
    
    cJSON* global_debounce = cJSON_GetObjectItemCaseSensitive(settings, "GlobalScriptDebounceMS");
    OPConfig::GlobalScriptDebounceMS = cJSON_IsNumber(global_debounce) ? global_debounce->valueint : 0;

    cJSON* multi_threaded_scripts = cJSON_GetObjectItemCaseSensitive(settings, "MultiThreadedScripts");
    OPConfig::MultiThreadedScripts = cJSON_IsBool(multi_threaded_scripts) ? multi_threaded_scripts->valueint : 0;

    cJSON* agnostic_roblox_process_type = cJSON_GetObjectItemCaseSensitive(settings, "AgnosticRobloxProcessType");
    OPConfig::AgnosticRobloxProcessType = cJSON_IsNumber(agnostic_roblox_process_type) ? (enum OPRoblox::AgnosticRobloxProcessType) agnostic_roblox_process_type->valueint : OPRoblox::AgnosticRobloxProcessType::ROBLOX_AGNOSTIC_PROCESS_NAME;

    cJSON* agnostic_roblox_process_name = cJSON_GetObjectItemCaseSensitive(settings, "AgnosticRobloxProcessName");
    const char* _agnostic_roblox_process_name_string = cJSON_IsString(agnostic_roblox_process_name) ? agnostic_roblox_process_name->valuestring : "";
    std::snprintf(OPConfig::AgnosticRobloxProcessName, 64, "%s", _agnostic_roblox_process_name_string);
    
    OPConfig::KillSwitchBinds.clear();
    cJSON* killswitch_binds = cJSON_GetObjectItemCaseSensitive(settings, "KillSwitchBinds");
    for (int i = 0; i < cJSON_GetArraySize(killswitch_binds); ++i) {
        cJSON* k = cJSON_GetArrayItem(killswitch_binds, i);
        if (cJSON_IsNumber(k)) OPConfig::KillSwitchBinds.push_back(k->valueint);
    }

    cJSON* platform = cJSON_GetObjectItemCaseSensitive(settings, "Platform");
    LoadPlatformDependent(platform);

    cJSON* scripts = cJSON_GetObjectItemCaseSensitive(json, "Scripts");
    for (int i = 0; i < cJSON_GetArraySize(scripts); ++i) {
        cJSON* s = cJSON_GetArrayItem(scripts, i);
        if (ScriptManager::InstallScript(s->string) < 0) continue;
        ScriptManager::LoadedScripts[ScriptManager::LoadedScripts.size() - 1]->binds.clear(); // for when you manually load

        cJSON* binds = cJSON_GetObjectItemCaseSensitive(s, "Binds");
        for (int j = 0; j < cJSON_GetArraySize(binds); ++j) {
            cJSON* key = cJSON_GetArrayItem(binds, j);
            if (cJSON_IsNumber(key)) ScriptManager::LoadedScripts[ScriptManager::LoadedScripts.size() - 1]->binds.push_back(key->valueint);
        }
    }

    spdlog::info("OPConfig: Loaded config file successfully.");
}