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

static void l_ParseWants(std::unique_ptr<Script>* s, lua_State *L) {
    lua_getglobal(L, "i_want");

    if (!lua_istable(L, -1)) {
        fprintf(stderr, "i_want is not a table\n");
        lua_pop(L, 1);
        return;
    }

    lua_pushnil(L);
    while (lua_next(L, -2) != 0) {
        if (lua_type(L, -2) == LUA_TSTRING && lua_isinteger(L, -1)) {
            const char *name = lua_tostring(L, -2);
            int type = (int)lua_tointeger(L, -1);
            s->get()->wants[name] = (enum OPApi::globalType) type;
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

    l_ParseWants(&s, L);

    s->path = path;
    s->name = std::string(name);
    s->description = std::string(description);
    s->author = std::string(author);

    lua_close(L);

    spdlog::info("\"{}\" by {} installed successfully", s->name, s->author);

    ScriptManager::LoadedScripts.push_back(std::move(s));
    return 0;
}
