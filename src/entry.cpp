
#ifdef OPEN_SHC_DLL

#include "core/Fixes.hpp"

#if OPENSHC_FIXES

#include "lua.hpp"

// setFix(key, enabled) -> true when the key names a fix in src/core/FixList.hpp
static int __cdecl lua_setFix(lua_State* L)
{
    char const* key = luaL_checkstring(L, 1);
    bool const value = lua_toboolean(L, 2) != 0;
    lua_pushboolean(L, OpenSHC::Fixes::setEnabled(key, value));
    return 1;
}

// listFixes() -> { [key] = "BUG" | "BEHAVIOUR", ... }
static int __cdecl lua_listFixes(lua_State* L)
{
    lua_newtable(L);
    for (int i = 0; i < OpenSHC::Fixes::FIX_COUNT; i++) {
        lua_pushstring(L, OpenSHC::Fixes::info[i].kind == OpenSHC::Fixes::BUG ? "BUG" : "BEHAVIOUR");
        lua_setfield(L, -2, OpenSHC::Fixes::info[i].key);
    }
    return 1;
}

extern "C" __declspec(dllexport) int __cdecl luaopen_OpenSHC(lua_State* L)
{
    lua_newtable(L);
    lua_pushcfunction(L, lua_setFix);
    lua_setfield(L, -2, "setFix");
    lua_pushcfunction(L, lua_listFixes);
    lua_setfield(L, -2, "listFixes");
    return 1;
}

#else

#include "lua.h"

extern "C" __declspec(dllexport) int __cdecl luaopen_OpenSHC(lua_State* L) { return 0; }

#endif

#endif

#ifdef OPEN_SHC_EXE

#include "OpenSHC/Global.func.hpp"

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PSTR lpCmdLine, int nCmdShow)
{
    return MACRO_CALL(OpenSHC::Global_Func::WinMain)(hInstance, hPrevInstance, lpCmdLine, nCmdShow);
}

#endif
