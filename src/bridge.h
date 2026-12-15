// What core.cpp and bridge.cpp give each other. bridge.cpp connects the modules taken over from ViceHook
// (third_party\vicehook: overlay, console, call tracer, pads, spawning, vehicle parts, story flow) to our core.
#pragma once
#include <windows.h>
#include <stdarg.h>

// core.cpp
void ShviLogV(const char* fmt, va_list args);
UINT8* ShviGameBase();
const wchar_t* ShviDataDir();                       // <game>\mods\ScriptHookVI
void* ShviNativeHandler(UINT64 hash);               // and keeps the survey away from that native from now on
bool ShviIsTickNative(UINT64 hash);
int ShviNativeTotal();
bool ShviNativeHandlerExists(UINT64 hash);
bool ShviScriptCanWait();
UINT64* ShviNativeCall(bool guard);
DWORD ShviLastFault();
void ShviSendKey(int vk, bool isDown);
void ShviAskReload();
int ShviModCount();
int ShviModInfo(int index, wchar_t* name, int cap, DWORD* error);
void ShviAddUnload(HMODULE module, void (*fn)());

// bridge.cpp
void ShviBridgeStart();                             // the game's code was found
void ShviTickBegin();                               // script thread, before the mods' scripts run
void ShviTickEnd();                                 // script thread, after them
void ShviOwnCalls(bool on);                         // this thread's native calls are ours, not the game's
bool ShviKeyTaken(int vk);                          // one of our own keys, or the console is open
bool ShviKeyRaw(int vk);                            // down, whatever a mod keeps from the game
void ShviDropMod(UINT8* lo, UINT8* hi);             // a mod with this address range is about to be unloaded
void ShviToast(const char* utf8);
UINT64 ShviTableHash(const char* name);             // GTA VI NativeDB name -> hash, 0 if it has no such name
