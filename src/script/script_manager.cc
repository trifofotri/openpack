#include <algorithm>
#include <script/script_manager.h>
#include <script/script.h>
#include <script/api.h>

#include <memory>
#include <cstring>
#include <spdlog/spdlog.h>
extern "C" {
#include <lauxlib.h>
#include <lua.h>
}

std::vector<std::unique_ptr<Script>> ScriptManager::LoadedScripts;
std::unordered_multimap<std::string, ScriptManager::CommonShared> ScriptManager::CommonSharedVariables;

static void l_ParseShared(std::unique_ptr<Script>* s, lua_State *L) {
    lua_getglobal(L, "shared");

    if (!lua_istable(L, -1)) {
        //spdlog::error("OPApi: shared is not a table.");
        lua_pop(L, 1);
        return;
    }

    lua_pushnil(L);
    while (lua_next(L, -2) != 0) {
        if (lua_type(L, -2) == LUA_TSTRING && lua_isinteger(L, -1)) {
            const char *name = lua_tostring(L, -2);
            int type = (int)lua_tointeger(L, -1);
            s->get()->shared_variables[name].type = (enum OPApi::globalType) type;
            s->get()->shared_variables[name].value = std::malloc(OPApi::SHARED_VARIBALE_MAX_SIZE); // im proud of this hack or whatever lol
            std::memset(s->get()->shared_variables[name].value, 0x0, OPApi::SHARED_VARIBALE_MAX_SIZE);
        }

        lua_pop(L, 1);
    }
    lua_pop(L, 1);
}

int ScriptManager::InstallScript(const std::string &path) {
    std::unique_ptr<Script> s = std::make_unique<Script>();

    lua_State *L = luaL_newstate();

    OPApi::Register(L);

    if (luaL_dofile(L, path.c_str()) != LUA_OK) {
        spdlog::error("OPApi: Lua error: {}",lua_tostring(L, -1));
        lua_close(L);
        return -1;
    }

    lua_getglobal(L, "metadata");
    lua_getfield(L, -1, "name");
    const char* name = lua_tostring(L, -1);

    for (auto& si : ScriptManager::LoadedScripts) {
        if (std::strcmp(name, si->name.c_str()) == 0) {
            spdlog::error("ScriptManager: A script with the name \"{}\" is already installed, openpack cannot have 2 scripts with the same name.", name);
            lua_close(L);
            return -4;
        }
    }

    lua_getglobal(L, "metadata");
    lua_getfield(L, -1, "description");
    const char* description = lua_tostring(L, -1);

    lua_getglobal(L, "metadata");
    lua_getfield(L, -1, "author");
    const char* author = lua_tostring(L, -1);
    
    if (!name || !description || !author) {
        spdlog::error("OPApi: Coudn't get metadata fields from script: \"{}\", make sure a global"
        "metadata table exists with all of the required fields!", path);
        return -2;
    }

    l_ParseShared(&s, L);

    s->path = path;
    s->name = std::string(name);
    s->description = std::string(description);
    s->author = std::string(author);

    lua_close(L);

    spdlog::info("ScriptManager: \"{}\" by {} installed successfully", s->name, s->author);

    ScriptManager::LoadedScripts.push_back(std::move(s));
    ScriptManager::UpdateCommonSharedVariables();
    return 0;
}

void ScriptManager::UpdateCommonSharedVariables() {
    ScriptManager::CommonSharedVariables.clear();
    for (auto& s : ScriptManager::LoadedScripts) {
        for (auto& v : s->shared_variables) {
            bool found = false;
            for (auto it = ScriptManager::CommonSharedVariables.begin(); it != ScriptManager::CommonSharedVariables.end(); ++it) {
                if (it->first == v.first && v.second.type == it->second.type) {
                    it->second.type = v.second.type;
                    it->second.values.push_back(v.second.value);
                    found = true;
                }
            }
            if (!found) {
                CommonShared n;
                n.type = v.second.type;
                n.values.push_back(v.second.value);
                CommonSharedVariables.emplace(v.first, std::move(n));
            }
        }
    }
    spdlog::info("ScriptManager: Common shared variables updated.");
}

void ScriptManager::UninstallScript(const Script* s) {
    std::string scriptName(s->name);
    auto it = std::find_if(LoadedScripts.begin(), LoadedScripts.end(),
        [s](const std::unique_ptr<Script>& p) {
            return p.get() == s;
    });

    if (it == LoadedScripts.end()) {
        spdlog::error("ScriptManager: Called ScriptManager::UninstallScript() with an invalid script. (\"{}\")", scriptName);
        return;
    }

    LoadedScripts.erase(it);
    spdlog::info("ScriptManager: Uninstalled script \"{}\" successfully.", scriptName);
    UpdateCommonSharedVariables();
}