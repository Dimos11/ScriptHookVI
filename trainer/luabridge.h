// NativeTrainerVI - Lua mods (docs/LUA-API.md), as ViceMenu runs them: scripts\<mod>\main.lua beside the trainer.
// The Lua host (lua\luahost.cpp, from ViceHook) and its game side (luagame.cpp) are built with ViceHook's own SDK
// types; this header is all the trainer sees of them, in plain types. Every function: script thread only.
#pragma once
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace lb {

enum { ROW_ACTION, ROW_TOGGLE, ROW_CHOICE, ROW_LINK, ROW_INFO };
struct Row { int kind; std::string label; bool on; int value; std::vector<std::string> options; int link; };
struct PageView { std::string title; std::vector<Row> rows; };
struct ModView { std::string label, error; bool on; std::vector<PageView> pages; };

struct Hooks {
    std::function<void(const std::string&)> notify, log;
    std::function<bool(uint64_t model)> changeModel;   // the player becomes a ped of this model; false when not
    std::function<bool()> backToOwn;
};
void Init(const Hooks& hooks);
int LoadAll(const std::wstring& scriptsDir, int* total);  // closes the mods loaded before; returns how many run
void Frame();
bool Bound(int vk);
bool Hotkey(int vk);
// An item was used. value: the new state of a toggle (0 / 1) or choice (0-based); ignored for an action.
void Select(uint32_t generation, size_t mod, size_t page, size_t item, int value);
uint32_t Generation();
bool TakeDirty(std::vector<ModView>* view);        // the pages changed: here they are
bool TakeOpen(size_t* mod, size_t* page);
bool TakeBack();
bool TakeAsk(std::string* title, std::string* start);
void Answer(const std::string& text);
void CancelAsk();

}  // namespace lb
