#pragma once

extern "C" {
#include <lua.h>
#include <lauxlib.h>
}

namespace OPApi {
    void Register(lua_State* L);

    int print(lua_State* L);
    int sleep(lua_State* L);
    int holdKey(lua_State* L);
    int releaseKey(lua_State* L);
    int moveMouse(lua_State* L);
    int moveMouseAbs(lua_State* L);
    int freezeGame(lua_State* L);
    int resumeGame(lua_State* L);
    int inputSequence(lua_State* L);
    int type(lua_State* L);
    int setClipboard(lua_State* L);
    int pasteClipboard(lua_State* L);
    
    enum globalType { TYPE_INT = 0, TYPE_FLOAT = 1, TYPE_STRING = 2, TYPE_BOOLEAN = 3 };
    static const size_t SHARED_VARIBALE_MAX_SIZE = 64;
}