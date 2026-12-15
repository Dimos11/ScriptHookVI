// ScriptHookVI SDK - same shape as ScriptHookV's main.h, so GTA V mod code ports with little change.
// Link against ScriptHookVI.lib. Build mods with the static CRT (/MT): the game folder holds the Xbox
// title's own msvcp140/vcruntime140, which a PC DLL must not pick up.
#pragma once
#include <windows.h>
#include <stdint.h>
#include <string.h>

#define IMPORT extern "C" __declspec(dllimport)

// Registers the script's main function; it runs on the game's script thread, in its own fiber.
IMPORT void scriptRegister(HMODULE module, void (*LP_SCRIPT_MAIN)());
IMPORT void scriptRegisterAdditionalThread(HMODULE module, void (*LP_SCRIPT_MAIN)());
IMPORT void scriptUnregister(HMODULE module);
// Gives control back to the game for at least 'time' ms. Call it in every loop of the script.
IMPORT void scriptWait(DWORD time);

IMPORT void nativeInit(UINT64 hash);
IMPORT void nativePush64(UINT64 val);
IMPORT PUINT64 nativeCall();

IMPORT UINT64* getGlobalPtr(int globalId);   // not available yet: returns nullptr
IMPORT int getGameVersion();

// key, repeats, scanCode, isExtended, isWithAlt, wasDownBefore, isUpNow
typedef void (*KeyboardHandler)(DWORD, WORD, BYTE, BOOL, BOOL, BOOL, BOOL);
IMPORT void keyboardHandlerRegister(KeyboardHandler handler);
IMPORT void keyboardHandlerUnregister(KeyboardHandler handler);

// --- ScriptHookVI extras
struct ShviStatus { int size; int ready; int natives; int nativesSeen; int ticks; unsigned scriptThread; UINT64 tickNative; UINT64 gameBase; };
IMPORT int shviNativeExists(UINT64 hash);
IMPORT void shviGetStatus(ShviStatus* status);
// Hash of a native by name, from the shared table mods\ScriptHookVI\natives.ini; 0 if not known yet.
IMPORT UINT64 shviNativeByName(const char* name);
IMPORT const wchar_t* shviModsDir();
IMPORT void shviLog(const char* text);
// Numbered marker in ScriptHookVI_events.tsv (only while tracing is on).
IMPORT void shviMark(int number);
IMPORT const char* shviVersion();
// Two-letter code of the user's language: "en", "tr", "de", "es" or "ru" (language= in ScriptHookVI.ini;
// auto = Windows display language, "en" when it is none of these). Use it to pick your mod's texts.
IMPORT const char* shviLanguage();

static inline void WAIT(DWORD time) { scriptWait(time); }

// In this game an entity handle is two script slots (16 bytes), and a vector is passed and returned
// packed as four floats in two slots.
struct Entity { UINT64 type; UINT64 id; bool valid() const { return type != 0; } };
struct Vector3 { float x, y, z, w; };

// --- The functions ScriptHookVI shares with ViceHook (same names and meaning, so a mod's source builds for either).
// Unless noted: script thread only, and they need a script fiber. Positions and sizes on screen are fractions of the
// window (0..1), colours 0xRRGGBBAA. Details: docs/DEVELOPING.md.

// Drawing lasts one frame: draw again every frame.
IMPORT void drawRect(float x, float y, float w, float h, uint32_t rgba);
IMPORT void drawText(const char* utf8, float x, float y, float size, uint32_t rgba, int align);   // align: 0 left, 1 centre, 2 right
IMPORT float getTextWidth(const char* utf8, float size);
IMPORT int createTexture(const char* utf8Path);                                                   // png/jpg/bmp/gif; -1 = not found
IMPORT void drawImage(int texture, float x, float y, float w, float h, float opacity);            // h <= 0 keeps the aspect ratio
IMPORT void showNotification(const char* utf8);                                                   // any thread

// Spawning. Model keys are 64-bit (trainer/data/spawnlist.h lists ~15,000); heading in degrees. FALSE = refused, see the log.
IMPORT BOOL spawnObject(uint64_t modelKey, Vector3 pos, Entity* out);
IMPORT BOOL spawnVehicle(uint64_t modelKey, Vector3 pos, float heading, Entity* out);
IMPORT BOOL spawnPed(uint64_t modelKey, Vector3 pos, float heading, Entity* out);
IMPORT BOOL giveWeapon(Entity ped, uint32_t weaponKey);

// Markers on the map and the minimap.
#define VH_MARKER_WAYPOINT 0x85C4987Bu
#define VH_MARKER_FRIENDLY 0xFAAB68A9u
#define VH_MARKER_OBJECTIVE 0x1857A152u
#define VH_MARKER_SAFEHOUSE 0xFA79D23Fu
IMPORT int mapMarkerAdd(Vector3 pos, uint32_t style);                  // marker id, 0 = none made
IMPORT int mapMarkerAddForEntity(Entity entity, uint32_t style);       // follows the entity
IMPORT BOOL mapMarkerMove(int id, Vector3 pos);
IMPORT BOOL mapMarkerRemove(int id);
IMPORT BOOL mapMarkerName(int id, uint32_t label);

// Vehicle parts (paint, rims, engine, ...): 32-bit ids of the game's part catalogue. A part replaces the one in its slot.
IMPORT int getVehicleParts(Entity vehicle, uint32_t* out, int cap);    // how many it has, -1 = cannot tell
IMPORT BOOL addVehiclePart(Entity vehicle, uint32_t part);
IMPORT BOOL removeVehiclePart(Entity vehicle, uint32_t part);

// Keyboard and pads. A block lasts until the end of the frame: ask again every frame.
#define VH_BLOCK_KEYBOARD 1
#define VH_BLOCK_PAD_NAV 2
IMPORT void blockGameInput(uint32_t what);
IMPORT void blockGameKey(int vk);
IMPORT int keyToText(DWORD vk, char* out, int cap);                    // the characters a key types on the user's layout
typedef struct VhPad { WORD buttons; BYTE leftTrigger, rightTrigger; SHORT thumbLX, thumbLY, thumbRX, thumbRY; } VhPad;
IMPORT BOOL getPadState(VhPad* out);                                   // XInput pads and, where the game runs on SDL 3, its pads
IMPORT int shviKeyDown(int vk);                                        // any thread: is the key down, even if blocked for the game; 0 while the console is open

// Story. These change the player's progress: ask the player first.
IMPORT BOOL addStoryCash();                                            // +$250,000, the game's own cheat
IMPORT int flowRun(const char* line, char* out, int cap);              // the console's "flow" command
typedef struct VhFlow { BOOL running, ticking, busy; int activeNodes; } VhFlow;
IMPORT BOOL getFlowState(VhFlow* out);
IMPORT BOOL setFlowRunning(BOOL run);
IMPORT int getFlowActiveNodes(uint32_t* out, int cap);

// Saves: holds the game's own saves for 'ms' more; returns the ones waiting (bits), 0xFFFFFFFF = cannot hold.
IMPORT uint32_t holdGameSaves(DWORD ms);
IMPORT void dropHeldSaves(uint32_t bits);
IMPORT int autosaveRunning();

// Called after every call the game's scripts make to a native, on the game's thread: return at once, call no natives.
typedef void (*NativeWatcher)(uint64_t id, const uint64_t* args, int argc, const uint64_t* ret);
IMPORT BOOL nativeWatch(uint64_t id, NativeWatcher watcher);

// Tiles on the in-game phone.
IMPORT BOOL phoneAppAdd(uint32_t id, uint64_t icon);
IMPORT BOOL phoneAppRemove(uint32_t id);
IMPORT int phoneAppShown(uint32_t id);

// About the game and the hook.
IMPORT BOOL nativeExists(uint64_t id);
IMPORT int getNativeCount();
IMPORT void* getGameBase();
IMPORT int getGameBuildName(char* out, int cap);
IMPORT bool gameStoryKnown();
IMPORT int getLayerName(char* out, int cap);                           // the runtime's exe: darner.exe, larp.exe, victory-amd.exe, ...
IMPORT int getLogPath(char* out, int cap);
IMPORT BOOL gameInView();
IMPORT void logLine(const char* utf8);
IMPORT void setPerfLog(BOOL on);
#define VH_KEY_CONSOLE 0
#define VH_KEY_RELOAD 1
IMPORT int getHookKey(int which);
IMPORT BOOL setHookKey(int which, int vk);

// Reloading while the game runs: only for mods that export "ShviHotReload" (see DEVELOPING.md).
IMPORT void requestPluginReload();
IMPORT void unloadHandlerRegister(HMODULE module, void (*handler)());
IMPORT int getPluginCount();
IMPORT int getPluginInfo(int index, char* name, int cap, uint32_t* error);
IMPORT int shviModFolder(HMODULE module, wchar_t* out, int cap);       // the folder the mod's .asi lies in


static inline void nativePush(Entity e) { nativePush64(e.type); nativePush64(e.id); }
static inline void nativePush(Vector3 v) { UINT64 q[2]; memcpy(q, &v, 16); nativePush64(q[0]); nativePush64(q[1]); }
static inline void nativePush(float f) { UINT64 v = 0; memcpy(&v, &f, 4); nativePush64(v); }
static inline void nativePush(int i) { nativePush64((UINT64)(UINT32)i); }
static inline void nativePush(bool b) { nativePush64(b ? 1 : 0); }
static inline void nativePush(UINT64 v) { nativePush64(v); }
static inline void nativePush(DWORD v) { nativePush64(v); }
static inline void nativePushAll() {}
template <typename T, typename... R> static inline void nativePushAll(T a, R... rest) { nativePush(a); nativePushAll(rest...); }

// invoke<Ret>(hash, args...) - Ret may be int, float, bool, Entity or Vector3.
template <typename Ret, typename... Args> static inline Ret invoke(UINT64 hash, Args... args)
{
    nativeInit(hash);
    nativePushAll(args...);
    Ret r; memcpy(&r, nativeCall(), sizeof(Ret));
    return r;
}
template <typename... Args> static inline void invokeVoid(UINT64 hash, Args... args)
{
    nativeInit(hash);
    nativePushAll(args...);
    nativeCall();
}
