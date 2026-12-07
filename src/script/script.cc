#include <script/script.h>
#include <script/api.h>

#include <spdlog/spdlog.h>

extern "C" {
#include <lua.h>
#include <lauxlib.h>
}

void Script::Run() {
    lua_State* L = luaL_newstate();
    
    if (luaL_dofile(L, this->path.c_str()) != LUA_OK) {
        spdlog::error("Lua error: {}",lua_tostring(L, -1));
        lua_close(L);
        this->running = false;
        return;
    }

    OPApi::Register(L);
    lua_getglobal(L, "start");
    if (lua_pcall(L, 0, 0, 0) != LUA_OK) {
        spdlog::error("ScriptManager: Script error: {}", lua_tostring(L, -1));
        lua_pop(L, 1);
    }
    lua_close(L);

    this->running = false;
}