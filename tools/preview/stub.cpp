// Stand-in for ScriptHookVI.dll, for looking at a mod's menu without the game (see preview.cpp).
// It answers what a mod asks at start-up and runs no script: every native "exists", nothing is ever called.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdlib.h>
#define EXPORT extern "C" __declspec(dllexport)
struct ShviStatus { int size; int ready; int natives; int nativesSeen; int ticks; unsigned scriptThread; UINT64 tickNative; UINT64 gameBase; };
static UINT64 g_ret[4];
EXPORT void scriptRegister(HMODULE, void (*)()) {}
EXPORT void scriptRegisterAdditionalThread(HMODULE, void (*)()) {}
EXPORT void scriptUnregister(HMODULE) {}
EXPORT void scriptWait(DWORD ms) { Sleep(ms); }
EXPORT void nativeInit(UINT64) {}
EXPORT void nativePush64(UINT64) {}
EXPORT PUINT64 nativeCall() { return g_ret; }
EXPORT int shviNativeExists(UINT64) { return 1; }
EXPORT void shviGetStatus(ShviStatus* s) { if (s && s->size >= (int)sizeof(ShviStatus)) { s->ready = 1; s->natives = 6829; s->nativesSeen = 0; s->ticks = 1; s->scriptThread = 0; s->tickNative = 0; s->gameBase = 0; } }
EXPORT UINT64 shviNativeByName(const char*) { return 1; }
EXPORT const wchar_t* shviModsDir() { return L"."; }
EXPORT void shviLog(const char*) {}
EXPORT void shviMark(int) {}
EXPORT const char* shviVersion() { return "0.10.0"; }
EXPORT const char* shviLanguage() { const char* l = getenv("PREVIEW_LANG"); return l && *l ? l : "en"; }
BOOL WINAPI DllMain(HINSTANCE, DWORD, LPVOID) { return TRUE; }

// The functions shared with ViceHook (0.10): nothing happens, nothing is made.
EXPORT int shviKeyDown(int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; }
EXPORT int shviModFolder(HMODULE m, wchar_t* out, int cap) { DWORD n = GetModuleFileNameW(m, out, cap); while (n && out[n - 1] != L'\\') --n; if (n) out[n - 1] = 0; return (int)n; }
EXPORT unsigned getHookVersion() { return 0x000A00; }
EXPORT int nativeExists(UINT64) { return 1; }
EXPORT int getHookKey(int which) { return which == 0 ? VK_F11 : 0; }
EXPORT void drawRect(float, float, float, float, unsigned) {}
EXPORT void drawText(const char*, float, float, float, unsigned, int) {}
EXPORT int createTexture(const char*) { return -1; }
EXPORT void drawImage(int, float, float, float, float, float) {}
EXPORT int spawnObject(UINT64, float*, void*) { return 0; }
EXPORT int spawnVehicle(UINT64, float*, float, void*) { return 0; }
EXPORT int spawnPed(UINT64, float*, float, void*) { return 0; }
EXPORT int giveWeapon(UINT64, UINT64, unsigned) { return 0; }
EXPORT int getVehicleParts(void*, unsigned*, int) { return -1; }
EXPORT int addVehiclePart(void*, unsigned) { return 0; }
EXPORT int removeVehiclePart(void*, unsigned) { return 0; }
EXPORT unsigned holdGameSaves(DWORD) { return 0xFFFFFFFF; }
EXPORT void dropHeldSaves(unsigned) {}
EXPORT int getFlowActiveNodes(unsigned*, int) { return -1; }
EXPORT int flowRun(const char*, char* out, int cap) { if (out && cap) out[0] = 0; return 0; }
EXPORT int addStoryCash() { return 0; }
EXPORT int getPadState(void*) { return 0; }
EXPORT void blockGameKey(int) {}
EXPORT void blockGameInput(unsigned) {}
