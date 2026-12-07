#include <script/script_manager.h>
#include <script/script.h>
#include <script/api.h>

#include <memory>
#include <spdlog/spdlog.h>
extern "C" {
#include <lauxlib.h>
#include <lua.h>
}

std::vector<std::unique_ptr<Script>> ScriptManager::LoadedScripts;

int ScriptManager::InstallScript(const std::string &path) {
    std::unique_ptr<Script> s = std::make_unique<Script>();

    lua_State *L = luaL_newstate();

    if (luaL_dofile(L, path.c_str()) != LUA_OK) {
        spdlog::error("Lua error: {}",lua_tostring(L, -1));
        lua_close(L);
        return -1;
    }

    lua_getglobal(L, "metadata");
    lua_getfield(L, -1, "name");
    const char* name = lua_tostring(L, -1);

    lua_getglobal(L, "metadata");
    lua_getfield(L, -1, "description");
    const char* description = lua_tostring(L, -1);

    lua_getglobal(L, "metadata");
    lua_getfield(L, -1, "author");
    const char* author = lua_tostring(L, -1);
    
    if (!name || !description || !author) {
        spdlog::error("Coudn't get metadata fields from script: \"{}\", make sure a global"
        "metadata table exists with all of the required fields!", path);
        return -2;
    }

    s->path = path;
    s->name = std::string(name);
    s->description = std::string(description);
    s->author = std::string(author);

    lua_close(L);

    spdlog::info("\"{}\" by {} installed successfully", s->name, s->author);

    ScriptManager::LoadedScripts.push_back(std::move(s));

    return 0;
}
