// NativeTrainerVI - the game side of the Lua host: what a Lua mod reaches of the game. After ViceMenu's MenuGame
// (ViceHook 0.10.0, https://github.com/0x000NULL/vicehook, MIT, (c) 2026 Ethan Aldrich). Built with ViceHook's SDK
// headers (third_party\vicehook\sdk\inc), whose functions ScriptHookVI.dll exports under the same names.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cstring>
#include <memory>
#include "main.h"
#include "nativecaller.h"
#include "lua/luahost.h"
#include "luabridge.h"
#include "data/spawnlist.h"

namespace {

lb::Hooks g_hooks;

lh::ModelKind KindOf(int shelf) { return shelf == 0 ? lh::VEHICLE : shelf == 1 ? lh::PED : lh::OBJECT; }
template <typename F> void EachModel(F f)
{
    auto shelf = [&](const SpawnShelf& s, int kind) { for (int g = 0; g < s.count; ++g) for (int i = 0; i < s.groups[g].count; ++i) f(s.groups[g].models[i], kind); };
    shelf(kVehicles, 0); shelf(kPeds, 1); for (auto& s : kProps) shelf(s, 2);
}

struct Game : lh::Game {
    bool native(uint64_t id, const uint64_t* cells, int n, uint64_t* ret, std::string* why) override
    {
        if (!nativeExists(id)) return *why = "not in this game", false;
        nativeInit(id);
        for (int i = 0; i < n; ++i) nativePush64(cells[i]);
        memcpy(ret, nativeCall(), 4 * sizeof(uint64_t));
        return true;
    }
    void notify(const std::string& t) override { if (g_hooks.notify) g_hooks.notify(t); }
    void log(const std::string& t) override { if (g_hooks.log) g_hooks.log(t); }
    bool spawn(lh::ModelKind k, uint64_t model, Vector3 at, float h, Entity* out) override
    {
        return (k == lh::VEHICLE ? spawnVehicle(model, at, h, out) : k == lh::PED ? spawnPed(model, at, h, out) : spawnObject(model, at, out)) != FALSE;
    }
    bool modelInfo(uint64_t key, std::string* name, lh::ModelKind* kind) override
    {
        bool found = false;
        EachModel([&](const SpawnModel& m, int k) { if (!found && m.key == key) { found = true; *name = m.name; *kind = KindOf(k); } });
        return found;
    }
    bool findModel(const std::string& name, uint64_t* key, lh::ModelKind* kind) override
    {
        bool found = false;
        EachModel([&](const SpawnModel& m, int k) { if (!found && name == m.name) { found = true; *key = m.key; *kind = KindOf(k); } });
        return found;
    }
    std::vector<uint32_t> parts(Entity v, bool* full) override
    {
        std::vector<uint32_t> ids(512);
        int n = v.valid() ? getVehicleParts(v, ids.data(), (int)ids.size()) : -1;
        if (n > (int)ids.size()) { ids.resize(n); n = getVehicleParts(v, ids.data(), n); }
        *full = n >= 0 && n <= (int)ids.size();
        ids.resize(*full ? n : 0);
        return ids;
    }
    bool addPart(Entity v, uint32_t id) override
    {
        if (!v.valid()) return false;
        if (addVehiclePart(v, id)) return true;
        vh::invoke<void>(0xF8D9720AB9633C40ull, v, (int)id);                   // the game's add-a-part native
        return true;
    }
    bool removePart(Entity v, uint32_t id) override
    {
        if (!v.valid() || !id) return false;
        if (!removeVehiclePart(v, id)) vh::invoke<void>(0xBAF45734DD937C4Eull, v, (int)id);
        return true;
    }
    bool changeModel(uint64_t key) override { return g_hooks.changeModel && g_hooks.changeModel(key); }
    bool backToOwn() override { return g_hooks.backToOwn && g_hooks.backToOwn(); }
    uint64_t session() override                                                // one value per run of the game
    {
        FILETIME made, ended, kernel, user;
        if (!GetProcessTimes(GetCurrentProcess(), &made, &ended, &kernel, &user)) return GetCurrentProcessId();
        return ((uint64_t)made.dwHighDateTime << 32 | made.dwLowDateTime) ^ GetCurrentProcessId();
    }
    uint64_t ticks() override { return GetTickCount64(); }
    uint32_t version() override { return getHookVersion(); }
};

Game g_game;
lh::Host& Host() { static lh::Host h(g_game); return h; }

}  // namespace

namespace lb {

void Init(const Hooks& hooks) { g_hooks = hooks; }
int LoadAll(const std::wstring& dir, int* total)
{
    int running = Host().loadAll(dir);
    if (total) *total = (int)Host().mods().size();
    return running;
}
void Frame() { Host().frame(); }
bool Bound(int vk) { return Host().bound(vk); }
bool Hotkey(int vk) { return Host().hotkey(vk); }
uint32_t Generation() { return Host().generation(); }
void Select(uint32_t gen, size_t mod, size_t page, size_t item, int value)
{
    auto& mods = Host().mods();
    if (gen != Host().generation() || mod >= mods.size() || page >= mods[mod]->pages.size() || item >= mods[mod]->pages[page].items.size()) return;
    lh::Item& it = mods[mod]->pages[page].items[item];
    if (it.kind == lh::Item::TOGGLE && it.on) *it.on = value != 0;
    if (it.kind == lh::Item::CHOICE && it.value && value >= 0 && value < (int)it.options.size()) *it.value = value;
    Host().select(gen, mod, page, item);
}
bool TakeDirty(std::vector<ModView>* view)
{
    if (!Host().takeDirty()) return false;
    view->clear();
    for (auto& mp : Host().mods()) {
        lh::Mod& m = *mp;
        ModView v; v.label = m.version.empty() ? m.name : m.name + " " + m.version; v.on = m.on; v.error = m.error.substr(0, m.error.find('\n'));
        for (auto& p : m.pages) {
            PageView pv; pv.title = p.title;
            for (auto& it : p.items) {
                Row r; r.kind = it.kind == lh::Item::ACTION ? ROW_ACTION : it.kind == lh::Item::TOGGLE ? ROW_TOGGLE : it.kind == lh::Item::CHOICE ? ROW_CHOICE : it.kind == lh::Item::LINK ? ROW_LINK : ROW_INFO;
                r.label = it.label; r.on = it.on && *it.on; r.value = it.value ? *it.value : 0; r.options = it.options; r.link = it.page;
                pv.rows.push_back(std::move(r));
            }
            v.pages.push_back(std::move(pv));
        }
        view->push_back(std::move(v));
    }
    return true;
}
bool TakeOpen(size_t* mod, size_t* page) { return Host().takeOpen(mod, page); }
bool TakeBack() { return Host().takeBack(); }
bool TakeAsk(std::string* title, std::string* start) { return Host().takeAsk(title, start); }
void Answer(const std::string& text) { Host().answer(text); }
void CancelAsk() { Host().cancelAsk(); }

}  // namespace lb
