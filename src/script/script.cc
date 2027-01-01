#include <script/script.h>
#include <script/api.h>

#include <spdlog/spdlog.h>

extern "C" {
#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>
}

static void l_ApplyShared(lua_State* L, Script* s) {
    lua_getglobal(L, "shared");
    if (!lua_istable(L, -1)) {
        lua_pop(L, 1);
        return;
    }
    int t = lua_gettop(L);

    lua_pushnil(L);
    while (lua_next(L, t) != 0) {
        lua_pop(L, 1);

        if (lua_type(L, -1) != LUA_TSTRING) continue;

        auto it = s->shared_variables.find(lua_tostring(L, -1));
        lua_pushvalue(L, -1); // copy of the key for rawset

        if (it == s->shared_variables.end() || it->second.value == nullptr) {
            lua_pushnil(L);
        } else {
            const void* v = it->second.value;
            switch (it->second.type) {
                case OPApi::TYPE_INT:
                    lua_pushinteger(L, *static_cast<const int*>(v));
                    break;
                case OPApi::TYPE_FLOAT:
                    lua_pushnumber(L, *static_cast<const float*>(v));
                    break;
                case OPApi::TYPE_STRING: {
                    const char* str = static_cast<const char*>(v);
                    lua_pushlstring(L, str, strnlen(str, OPApi::SHARED_VARIBALE_MAX_SIZE));
                    break;
                }
                case OPApi::TYPE_BOOLEAN: {
                    lua_pushboolean(L, *(bool*) v);
                    break;
                }
                default:
                    lua_pushnil(L);
                    break;
            }
        }
        lua_rawset(L, t); // shared[key] = value
    }
    lua_pop(L, 1); // pop shared
}

lua_State* Script::RunStart() {
    lua_State* L = luaL_newstate();
    
    luaL_requiref(L, LUA_MATHLIBNAME, luaopen_math, 1);
    lua_pop(L, 1); 
    
    OPApi::Register(L);
    if (luaL_dofile(L, this->path.c_str()) != LUA_OK) {
        spdlog::error("OPApi: Lua error: {}",lua_tostring(L, -1));
        lua_close(L);
        return nullptr;
    }

    l_ApplyShared(L, this);
    
    lua_getglobal(L, "start");
    if (lua_pcall(L, 0, 0, 0) != LUA_OK) {
        spdlog::error("OPApi: Script error: {}", lua_tostring(L, -1));
        lua_pop(L, 1);
    }
    return L;
}

void Script::RunFinish(lua_State *L) {
    lua_getglobal(L, "finish");

    if (!lua_isnil(L, -1) && lua_pcall(L, 0, 0, 0) != LUA_OK) {
        spdlog::error("OPApi: Script error: {}", lua_tostring(L, -1));
        lua_pop(L, 1);
        return;
    }

    lua_close(L);
}