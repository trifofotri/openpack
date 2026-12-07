#include <script/api.h>

#include <spdlog/spdlog.h>
#include <thread>
#include <chrono>

int OPApi::print(lua_State* L) {
    const char* s = lua_tostring(L, 1);
    spdlog::info("Lua: {}", s);
    return 0;
}

int OPApi::sleep(lua_State* L) {
    int ms = lua_tointeger(L, 1);
    std::this_thread::sleep_for(std::chrono::milliseconds(ms));
    return 0;
}

void OPApi::Register(lua_State* L) {
    lua_pushcfunction(L, OPApi::print);
    lua_setglobal(L, "print");

    lua_pushcfunction(L, OPApi::sleep);
    lua_setglobal(L, "sleep");
}