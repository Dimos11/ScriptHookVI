// Connects the modules taken over from ViceHook 0.10.0 (third_party\vicehook, MIT, (c) 2026 Ethan Aldrich) to our core:
// it provides what their core.h asks for. Parts of this file follow ViceHook's src\core.cpp.
#define VICEHOOK_BUILDING
#include <windows.h>
#include <xinput.h>
#include <stdio.h>
#include <string>
#include <unordered_map>
#include "MinHook.h"
#include "bridge.h"
#include "../third_party/vicehook/src/core.h"
#include "../third_party/vicehook/sdk/inc/main.h"

static const NativeInfo g_table[] = {
#include "../third_party/vicehook/src/native_table.inc"
};
static std::unordered_map<uint64_t, const NativeInfo*> g_byId;
static std::unordered_map<std::string, const NativeInfo*> g_byName;
static bool g_started;

thread_local bool t_ours;
std::atomic<bool> g_perfLog{ false };

static std::string Upper(std::string s) { for (char& c : s) c = (char)toupper((unsigned char)c); return s; }
static void IndexTable()
{
    static bool done = false; if (done) return; done = true;
    for (auto& n : g_table) { g_byId[n.id] = &n; g_byName[Upper(n.name)] = &n; }
}

void vhLog(const char* fmt, ...) { va_list a; va_start(a, fmt); ShviLogV(fmt, a); va_end(a); }
double perfMs()
{
    LARGE_INTEGER f, c; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&c);
    return c.QuadPart * 1000.0 / f.QuadPart;
}
const NativeInfo* nativeInfo(uint64_t id) { auto it = g_byId.find(id); return it == g_byId.end() ? nullptr : it->second; }
const NativeInfo* nativeByName(const std::string& upper) { auto it = g_byName.find(upper); return it == g_byName.end() ? nullptr : it->second; }
const NativeInfo* nativeTable(size_t* count) { *count = sizeof g_table / sizeof g_table[0]; return g_table; }
void* nativeHandler(uint64_t id) { return ShviNativeHandler(id); }
bool scriptCanWait() { return ShviScriptCanWait(); }
bool nativeHooked(uint64_t id) { return ShviIsTickNative(id); }
uint8_t* gameBase() { return ShviGameBase(); }
const std::wstring& vhDir() { static const std::wstring d = ShviDataDir(); return d; }
void requestReload() { ShviAskReload(); }
int cellsOf(const char* t) { return !t || !*t ? 0 : *t == 'c' ? atoi(t + 1) : *t == 'e' || *t == 'v' ? 2 : 1; }
int nativeLastFault() { return (int)ShviLastFault(); }
uint64_t* nativeCallUncounted() { return ShviNativeCall(false); }

// ---------------------------------------------------------------------------------------------- the game's build
static uint32_t BuildStamp()
{
    static uint32_t stamp;
    if (uint8_t* b = stamp ? nullptr : gameBase()) {
        __try {
            auto nt = (IMAGE_NT_HEADERS64*)(b + ((IMAGE_DOS_HEADER*)b)->e_lfanew);
            if (((IMAGE_DOS_HEADER*)b)->e_magic == IMAGE_DOS_SIGNATURE && nt->Signature == IMAGE_NT_SIGNATURE) stamp = nt->FileHeader.TimeDateStamp;
        } __except (EXCEPTION_EXECUTE_HANDLER) {}
    }
    return stamp;
}
const BuildInfo* knownBuild()
{
    static const BuildInfo b = { 1794606036, "Xbox Series 1.0.2.1", true };
    return BuildStamp() == b.timestamp ? &b : nullptr;
}
bool storyLayoutKnown() { return knownBuild() && knownBuild()->story; }

// ---------------------------------------------------------------------------------------------- our own keys
static int g_keys[VH_KEY_COUNT] = { VK_F11, 0 };      // console, reload
static const wchar_t* const kKeyIni[VH_KEY_COUNT] = { L"console_key", L"reload_key" };
static const struct { int vk; const char* name; } kKeyNames[] = {
    { VK_INSERT, "Insert" }, { VK_OEM_3, "`" }, { VK_HOME, "Home" }, { VK_END, "End" }, { VK_PRIOR, "Page Up" }, { VK_NEXT, "Page Down" },
    { VK_DELETE, "Delete" }, { VK_PAUSE, "Pause" }, { VK_SCROLL, "Scroll Lock" }, { VK_MULTIPLY, "Num *" }, { VK_DIVIDE, "Num /" },
    { VK_SUBTRACT, "Num -" }, { VK_ADD, "Num +" }, { VK_DECIMAL, "Num ." },
};
static std::string KeyText(int vk)
{
    if (vk <= 0) return "none";
    if (vk >= VK_F1 && vk <= VK_F24) return "F" + std::to_string(vk - VK_F1 + 1);
    if ((vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9')) return std::string(1, (char)vk);
    if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9) return "Num " + std::to_string(vk - VK_NUMPAD0);
    for (auto& k : kKeyNames) if (k.vk == vk) return k.name;
    char b[8]; snprintf(b, sizeof b, "0x%02X", vk); return b;
}
static bool KeyUsable(int vk) { return vk == 0 || (vk >= 8 && vk < 255 && !(vk >= VK_GAMEPAD_A && vk <= VK_GAMEPAD_RIGHT_THUMBSTICK_LEFT)); }
static int KeyFromText(const std::string& t)
{
    std::string u = Upper(t);
    if (u.empty() || u == "NONE" || u == "OFF" || u == "0") return 0;
    if (u.size() > 2 && u[0] == '0' && u[1] == 'X') return (int)strtol(u.c_str(), nullptr, 16);
    for (int vk = 1; vk < 255; ++vk) if (Upper(KeyText(vk)) == u) return vk;
    return -1;
}
static std::wstring IniPath() { return vhDir() + L"\\ScriptHookVI.ini"; }
std::string hookKeyText(int which) { return KeyText(getHookKey(which)); }
VH_API int getHookKey(int which) { return which >= 0 && which < VH_KEY_COUNT ? g_keys[which] : -1; }
VH_API BOOL setHookKey(int which, int vk)
{
    if (which < 0 || which >= VH_KEY_COUNT || !KeyUsable(vk) || (vk && g_keys[1 - which] == vk)) return FALSE;
    g_keys[which] = vk;
    std::string t = vk == '0' ? "0x30" : KeyText(vk);
    WritePrivateProfileStringW(L"keys", kKeyIni[which], std::wstring(t.begin(), t.end()).c_str(), IniPath().c_str());
    return TRUE;
}
static void LoadKeys()
{
    for (int i = 0; i < VH_KEY_COUNT; ++i) {
        wchar_t w[64]; GetPrivateProfileStringW(L"keys", kKeyIni[i], L"?", w, 64, IniPath().c_str());
        if (*w == L'?') continue;
        char a[128]; WideCharToMultiByte(CP_UTF8, 0, w, -1, a, sizeof a, nullptr, nullptr);
        int vk = KeyFromText(a);
        if (vk < 0 || !KeyUsable(vk)) vhLog("ScriptHookVI.ini: %ls=%s is not a key; keeping %s", kKeyIni[i], a, KeyText(g_keys[i]).c_str());
        else g_keys[i] = vk;
    }
    if (g_keys[0] && g_keys[0] == g_keys[1]) g_keys[1] = 0;
}
bool ShviKeyTaken(int vk) { return g_started && (consoleOpen() || vk == g_keys[0] || vk == g_keys[1]); }

static const struct { WORD bit; BYTE vk; } kPadKeys[] = {
    { XINPUT_GAMEPAD_A, VK_GAMEPAD_A }, { XINPUT_GAMEPAD_B, VK_GAMEPAD_B }, { XINPUT_GAMEPAD_X, VK_GAMEPAD_X }, { XINPUT_GAMEPAD_Y, VK_GAMEPAD_Y },
    { XINPUT_GAMEPAD_RIGHT_SHOULDER, VK_GAMEPAD_RIGHT_SHOULDER }, { XINPUT_GAMEPAD_LEFT_SHOULDER, VK_GAMEPAD_LEFT_SHOULDER },
    { XINPUT_GAMEPAD_DPAD_UP, VK_GAMEPAD_DPAD_UP }, { XINPUT_GAMEPAD_DPAD_DOWN, VK_GAMEPAD_DPAD_DOWN },
    { XINPUT_GAMEPAD_DPAD_LEFT, VK_GAMEPAD_DPAD_LEFT }, { XINPUT_GAMEPAD_DPAD_RIGHT, VK_GAMEPAD_DPAD_RIGHT },
    { XINPUT_GAMEPAD_START, VK_GAMEPAD_MENU }, { XINPUT_GAMEPAD_BACK, VK_GAMEPAD_VIEW },
    { XINPUT_GAMEPAD_LEFT_THUMB, VK_GAMEPAD_LEFT_THUMBSTICK_BUTTON }, { XINPUT_GAMEPAD_RIGHT_THUMB, VK_GAMEPAD_RIGHT_THUMBSTICK_BUTTON },
};
extern bool g_inputStarted;                                                  // input.cpp: a mod asked for a pad or a block

static void Keys()
{
    static bool was[256]; static WORD padWas; static uint8_t trigWas;
    DWORD pid = 0; GetWindowThreadProcessId(GetForegroundWindow(), &pid);
    bool focus = pid == GetCurrentProcessId();
    for (int vk = 8; vk < 255; ++vk) {
        if (!consoleOpen() && vk != g_keys[0] && vk != g_keys[1]) { was[vk] = true; continue; }   // held when the console opens: not a press
        bool d = focus && keyDownRaw(vk);
        if (d == was[vk]) continue;
        was[vk] = d; if (!d) continue;
        if (vk == g_keys[VH_KEY_CONSOLE]) consoleToggle();
        else if (vk == g_keys[VH_KEY_RELOAD]) ShviAskReload();
        else consoleKey(vk);
    }
    if (!g_inputStarted) return;                                            // no mod uses pads: none is read
    bool ok = (focus || overlayGameInView()) && !consoleOpen();
    WORD pad = ok ? padButtonsRaw() : 0; uint8_t trig = ok ? padTriggersRaw() : 0;
    for (auto& k : kPadKeys) if ((pad ^ padWas) & k.bit) ShviSendKey(k.vk, (pad & k.bit) != 0);
    if ((trig ^ trigWas) & 1) ShviSendKey(VK_GAMEPAD_LEFT_TRIGGER, trig & 1);
    if ((trig ^ trigWas) & 2) ShviSendKey(VK_GAMEPAD_RIGHT_TRIGGER, (trig & 2) != 0);
    padWas = pad; trigWas = trig;
}

// ---------------------------------------------------------------------------------------------- start and tick
static void Patterns()
{
    __try { patternsResolve(gameBase()); } __except (EXCEPTION_EXECUTE_HANDLER) { vhLog("engine patterns: could not search the game's code"); }
}
void ShviBridgeStart()
{
    IndexTable();
    LoadKeys();
    if (GetPrivateProfileIntW(L"debug", L"perf_log", 0, IniPath().c_str())) g_perfLog = true;
    MH_STATUS st = MH_Initialize();
    if (st != MH_OK && st != MH_ERROR_ALREADY_INITIALIZED) vhLog("MinHook did not start (%s): call tracing, watching and input blocking are off", MH_StatusToString(st));
    Patterns();
    overlayStart();
    consoleStart();
    g_started = true;
    char ver[64]; getGameBuildName(ver, sizeof ver);
    vhLog("game build %u (%s); console key %s, reload key %s", BuildStamp(), *ver ? ver : "unknown", KeyText(g_keys[0]).c_str(), KeyText(g_keys[1]).c_str());
}

static PerfStat g_scripts; static double g_perfAt, g_perfFrom;
void ShviTickBegin()
{
    if (!g_started) return;
    overlayBeginFrame();
    Keys();
    g_perfAt = g_perfLog ? perfMs() : 0;
}
static void EndGuarded()
{
    __try { traceTick(); flowTick(); mapMarkersTick(); overlayToasts(); }
    __except (EXCEPTION_EXECUTE_HANDLER) { static int n; if (n++ < 5) vhLog("end of frame: exception %08lx", GetExceptionCode()); }
}
void ShviTickEnd()
{
    if (!g_started) return;
    if (g_perfAt) {
        double now = perfMs(); g_scripts.add(now - g_perfAt); if (!g_perfFrom) g_perfFrom = now;
        if (now - g_perfFrom > 10000) { vhLog("perf: %ld ticks, mods avg %.2f ms, max %.2f ms", g_scripts.n, g_scripts.avg(), g_scripts.max); g_scripts = PerfStat(); g_perfFrom = now; }
    }
    EndGuarded();
    inputEndFrame();
    overlayEndFrame();
}
bool ShviKeyRaw(int vk) { return keyDownRaw(vk); }
void ShviOwnCalls(bool on) { t_ours = on; }
void ShviDropMod(UINT8*, UINT8*) { watchersDrop(); phoneAppsDrop(); mapMarkersDrop(); }
void ShviToast(const char* utf8) { showNotification(utf8); }
UINT64 ShviTableHash(const char* name) { IndexTable(); const NativeInfo* n = nativeByName(Upper(name)); return n ? n->id : 0; }

// ---------------------------------------------------------------------------------------------- exports
static int Copy(const char* s, char* out, int cap) { if (out && cap > 0) snprintf(out, cap, "%s", s); return (int)strlen(s); }
static int Copy(const std::wstring& w, char* out, int cap)
{
    char b[MAX_PATH * 3] = ""; WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, b, sizeof b, nullptr, nullptr);
    return Copy(b, out, cap);
}
VH_API BOOL nativeExists(uint64_t id) { return ShviNativeHandlerExists(id); }
VH_API BOOL gameInView() { return overlayGameInView() ? TRUE : FALSE; }
VH_API void logLine(const char* utf8) { vhLog("[mod] %s", utf8 ? utf8 : ""); }
VH_API void setPerfLog(BOOL on) { g_perfLog = on != FALSE; }
VH_API void* getGameBase() { return gameBase(); }
VH_API int getNativeCount() { return ShviNativeTotal(); }
VH_API int getLogPath(char* out, int cap) { return Copy(vhDir() + L"\\ScriptHookVI.log", out, cap); }
VH_API int getGameBuildName(char* out, int cap) { const BuildInfo* b = knownBuild(); return Copy(b ? b->name : "", out, cap); }
VH_API bool gameStoryKnown() { return storyLayoutKnown(); }
VH_API int getLayerName(char* out, int cap)
{
    wchar_t exe[MAX_PATH] = L""; GetModuleFileNameW(nullptr, exe, MAX_PATH);
    const wchar_t* b = wcsrchr(exe, L'\\'); return Copy(std::wstring(b ? b + 1 : exe), out, cap);
}
VH_API void pluginsReload() { ShviAskReload(); }
VH_API void requestPluginReload() { ShviAskReload(); }
VH_API void unloadHandlerRegister(HMODULE module, void (*handler)()) { if (handler) ShviAddUnload(module, handler); }
VH_API int getPluginCount() { return ShviModCount(); }
VH_API int getPluginInfo(int index, char* name, int cap, uint32_t* error)
{
    wchar_t w[MAX_PATH]; DWORD e = ERROR_NOT_FOUND;
    if (!ShviModInfo(index, w, MAX_PATH, &e)) { if (error) *error = e; return -1; }
    if (error) *error = e;
    return Copy(std::wstring(w), name, cap);
}
// Is the key down, whatever a mod keeps from the game (blockGameInput)? For a mod's own menu keys.
extern "C" __declspec(dllexport) int shviKeyDown(int vk) { return !consoleOpen() && keyDownRaw(vk) ? 1 : 0; }

// The version a mod may ask for: ours, as ViceHook packs it (major << 16 | minor << 8 | patch).
extern "C" __declspec(dllexport) const char* shviVersion();
VH_API uint32_t getHookVersion() { int a = 0, b = 0, c = 0; sscanf_s(shviVersion(), "%d.%d.%d", &a, &b, &c); return a << 16 | b << 8 | c; }
VH_API int getHookBuild(char* out, int cap) { return Copy(std::string("ScriptHookVI ").append(shviVersion()).c_str(), out, cap); }

