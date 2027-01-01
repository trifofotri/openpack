#include <script/api.h>
#include <roblox/roblox.h>
#include <input/common.h>
#include <misc/clipboard.h>

#include <SDL_clipboard.h>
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

int OPApi::holdKey(lua_State* L) {
    const char* ks = lua_tostring(L, 1);
    InputCommon::HoldKey(ks);
    return 0;
}

int OPApi::releaseKey(lua_State* L) {
    const char* ks = lua_tostring(L, 1);
    InputCommon::ReleaseKey(ks);
    return 0;
}

int OPApi::moveMouse(lua_State* L) {
    int rx = lua_tointeger(L, 1);
    int ry = lua_tointeger(L, 2);
    InputCommon::MoveMouse(rx, ry);
    return 0;
}

int OPApi::moveMouseAbs(lua_State* L) {
    int x = lua_tointeger(L, 1);
    int y = lua_tointeger(L, 2);
    InputCommon::MoveMouseAbs(x, y);
    return 0;
}

int OPApi::freezeGame(lua_State *L) {
    OPRoblox::FreezeGame();
    return 0;
}

int OPApi::resumeGame(lua_State *L) {
    OPRoblox::UnfreezeGame();
    return 0;
}

int OPApi::inputSequence(lua_State *L) {
    const char* seq = lua_tostring(L, 1);
    int holdDuration = lua_tointeger(L, 2);
    int delay = lua_tointeger(L, 3);
    InputCommon::InputSequence(seq, holdDuration, delay);
    return 0;
}

// bad
int OPApi::type(lua_State* L) {
    const char* string = lua_tostring(L, 1);
    int holdDuration = lua_tointeger(L, 2);
    int delay = lua_tointeger(L, 3);
    InputCommon::Type(string, holdDuration, delay);
    return 0;
}

int OPApi::setClipboard(lua_State* L) {
    const char* string = lua_tostring(L, 1);
    OPClipboard::SetClipboard(string);
    return 0;
}

int OPApi::pasteClipboard(lua_State* L) {
    OPClipboard::PasteClipboard();
    return 0;
}

void l_pushtablestring(lua_State* L , char* key , char* value) {
    lua_pushstring(L, key);
    lua_pushstring(L, value);
    lua_settable(L, -3);
} 

void OPApi::Register(lua_State* L) {
    lua_pushcfunction(L, OPApi::print);
    lua_setglobal(L, "print");

    lua_pushcfunction(L, OPApi::sleep);
    lua_setglobal(L, "sleep");

    lua_pushcfunction(L, OPApi::holdKey);
    lua_setglobal(L, "holdKey");

    lua_pushcfunction(L, OPApi::releaseKey);
    lua_setglobal(L, "releaseKey");

    lua_pushcfunction(L, OPApi::moveMouse);
    lua_setglobal(L, "moveMouse");

    lua_pushcfunction(L, OPApi::moveMouseAbs);
    lua_setglobal(L, "moveMouseAbs");

    lua_pushcfunction(L, OPApi::freezeGame);
    lua_setglobal(L, "freezeGame");

    lua_pushcfunction(L, OPApi::resumeGame);
    lua_setglobal(L, "resumeGame");

    lua_pushcfunction(L, OPApi::inputSequence);
    lua_setglobal(L, "inputSequence");

    //lua_pushcfunction(L, OPApi::type);
    //lua_setglobal(L, "type");

    lua_pushcfunction(L, OPApi::setClipboard);
    lua_setglobal(L, "setClipboard");

    lua_pushcfunction(L, OPApi::pasteClipboard);
    lua_setglobal(L, "pasteClipboard");

    lua_newtable(L);
    lua_pushinteger(L, TYPE_INT);
    lua_setfield(L, -2, "int");

    lua_pushinteger(L, TYPE_FLOAT);
    lua_setfield(L, -2, "float");

    lua_pushinteger(L, TYPE_STRING);
    lua_setfield(L, -2, "string");

    lua_pushinteger(L, TYPE_BOOLEAN);
    lua_setfield(L, -2, "bool");

    lua_setglobal(L, "types");
}