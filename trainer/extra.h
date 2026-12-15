// NativeTrainerVI - the features taken over from ViceMenu, the menu of ViceHook 0.10.0
// (https://github.com/0x000NULL/vicehook, MIT, (c) 2026 Ethan Aldrich; licence in data\LICENSE-ViceHook.txt):
// player, vehicle, weather, world, spawning, prop editor, garage, places, missions, hotkeys and pad control.
// The lists in data\ are theirs, unchanged. Part of trainer.cpp; texts stand beside their item, one per language
// in the order of enum Lang (English, Turkish, German, Spanish, Russian).
#pragma once
#include "natives.h"
#include "data/spawnlist.h"
#include "data/landmarks.h"
#include "data/perflist.h"
#include "data/storylist.h"
#define GiveWeapon WeaponEntry                             // the list's struct has the name of a function of trainer.cpp
#include "data/weaponlist.h"
#undef GiveWeapon

struct Tx { const wchar_t* t[LANG_COUNT]; };
static const wchar_t* Tr(const Tx& x) { return x.t[g_lang] ? x.t[g_lang] : x.t[LANG_EN]; }
static std::wstring Wide(const char* s) { wchar_t w[512]; MultiByteToWideChar(CP_UTF8, 0, s, -1, w, 512); return w; }
static std::string Utf8(const wchar_t* s) { char a[1024]; WideCharToMultiByte(CP_UTF8, 0, s, -1, a, sizeof a, nullptr, nullptr); return a; }
static void Say(const Tx& x, DWORD ms = 4000) { Toast(Tr(x), ms); }
static void SayF(Tx x, ...) { wchar_t b[160]; va_list a; va_start(a, x); _vsnwprintf_s(b, 160, _TRUNCATE, Tr(x), a); va_end(a); Toast(b, 5000); }

// Shared between the menu thread (shows) and the script thread (changes): lists below, always under this lock.
struct Lock { CRITICAL_SECTION c; Lock() { InitializeCriticalSection(&c); } };
static Lock g_dataLock;
struct Hold { Hold() { EnterCriticalSection(&g_dataLock.c); } ~Hold() { LeaveCriticalSection(&g_dataLock.c); } };
static std::vector<std::function<void()>> g_jobs;           // run by the script, in order
static volatile LONG g_refresh;                             // a list shown may have changed: build the page again
static void Run(std::function<void()> f) { Hold h; g_jobs.push_back(std::move(f)); }
static void RunJobs()
{
    std::vector<std::function<void()>> now; { Hold h; now.swap(g_jobs); }
    for (auto& f : now) f();
}

// ------------------------------------------------------------------------------------------ building pages
static Item Act(const Tx& x, std::function<void()> f) { Item i = {}; i.link = -1; i.own = Tr(x); i.id = x.t[LANG_EN]; i.run = std::move(f); return i; }
static Item Tog(const Tx& x, bool* on, std::function<void(bool)> changed = nullptr) { Item i = {}; i.link = -1; i.own = Tr(x); i.id = x.t[LANG_EN]; i.toggle = on; i.onToggle = std::move(changed); return i; }
static Item Cho(const Tx& x, int* at, std::vector<std::wstring> options, std::function<void(int)> changed = nullptr)
{
    Item i = {}; i.link = -1; i.own = Tr(x); i.choice = at; i.options = std::move(options); i.onChoice = std::move(changed); return i;
}
static Item Nudge(const Tx& x, std::function<void(int)> f) { Item i = {}; i.link = -1; i.own = Tr(x); i.nudge = std::move(f); return i; }
static Item Note(const std::wstring& t) { Item i = {}; i.link = -1; i.own = t; i.info = true; return i; }
static Item To(const std::wstring& t, int page) { Item i = {}; i.link = page; i.own = t; return i; }
static Item Named(const std::wstring& t, std::function<void()> f, const std::wstring& id = L"") { Item i = {}; i.link = -1; i.own = t; i.id = id; i.run = std::move(f); return i; }
static int AddPage(const std::wstring& name, int parent, std::vector<Item> items = {}, std::function<void(Page&)> build = nullptr)
{
    Page p = {}; p.title = -1; p.name = name; p.parent = parent; p.items = std::move(items); p.build = std::move(build);
    g_pages.push_back(std::move(p));
    return (int)g_pages.size() - 1;
}
static std::vector<std::wstring> Nums(const float* v, int n, const wchar_t* fmt)
{
    std::vector<std::wstring> o; wchar_t b[32];
    for (int i = 0; i < n; ++i) { swprintf(b, 32, fmt, v[i]); o.push_back(b); }
    return o;
}

// ------------------------------------------------------------------------------------------ helpers (script thread)
static Vector3 V3(float x, float y, float z) { return { x, y, z, 0 }; }
static Entity MyVehicle() { return PED::GET_VEHICLE_PED_IS_USING(Player(), FALSE); }
static Entity Mover() { Entity v = MyVehicle(); return v.valid() ? v : Player(); }
static bool Same(Entity a, Entity b) { return a.type == b.type && a.id == b.id; }
static bool Exists(Entity e) { return e.valid() && ENTITY::DOES_ENTITY_EXIST(e); }
static void Place(Entity e, Vector3 p) { ENTITY::SET_ENTITY_COORDS(e, p, FALSE, FALSE, FALSE, FALSE, -1.0f); }
static void Remove(Entity e) { if (Exists(e)) ENTITY::DELETE_ENTITY((Any)&e); }          // the native takes a pointer
static Entity NeedVehicle()
{
    Entity v = MyVehicle();
    if (!v.valid()) Say({ L"Get in a vehicle first", L"Önce bir araca bin", L"Steig zuerst in ein Fahrzeug", L"Sube primero a un vehículo", L"Сначала сядьте в транспорт" });
    return v;
}
static bool GroundZ(Vector3 at, float* z)
{
    static struct alignas(16) { Vector3 normal; float z; } o; memset(&o, 0, sizeof o); at.z = 1000.0f;
    if (!MISC::GET_GROUND_Z_AND_NORMAL_FOR_3D_COORD(at, (Any)&o.z, (Any)&o.normal)) return false;
    *z = o.z; return true;
}
static void Launch(Entity e, float forward, float up)
{
    Vector3 f = ENTITY::GET_ENTITY_FORWARD_VECTOR(e);
    ENTITY::SET_ENTITY_VELOCITY(e, V3(f.x * forward, f.y * forward, up));
}
static const Tx kRefused = { L"The game refused %ls", L"Oyun %ls için izin vermedi", L"Das Spiel hat %ls abgelehnt", L"El juego rechazó %ls", L"Игра отклонила %ls" };

// ------------------------------------------------------------------------------------------ state
static struct {
    bool policeIgnore, everyoneIgnore, noRagdoll, invisible, fastRun, freeze, superJump, waterWalk, explosive, oneShot, clip;
    bool vehGod, vehRepair, seatbelt, vehInvisible;
    bool clockFrozen, clockSync, holdWeather, noCops, noTrains, noBoats, flee, showPos, showSpeed;
    int runRate, power, timeScale, weather, rain, wind, gravity, traffic = 4, peds = 4, moveStep = 2, turnStep = 2;
    int savedWanted = -1, wanted;
} S;
// SET_PED_MOVE_RATE_OVERRIDE takes 0 to 1.15 in this build and ignores the rest, so the last step is its limit.
static const float kRates[] = { 1.05f, 1.1f, 1.15f }, kScales[] = { 1.0f, 0.75f, 0.5f, 0.25f }, kDensity[] = { 0, 0.25f, 0.5f, 0.75f, 1.0f, 1.5f, 2.0f };
static const float kPower[] = { 1, 2, 5, 10, 25, 50 }, kRain[] = { 0, 0.25f, 0.5f, 1.0f }, kWind[] = { 0, 3, 8, 12 };
static const float kMoveSteps[] = { 0.05f, 0.25f, 1.0f, 5.0f }, kTurnSteps[] = { 1, 5, 15, 45 }, kRad = 3.14159265f / 180.0f;
static const char* const kWeathers[] = { "sunny", "am_clear", "highpressure", "am_mixed", "fog", "am_fog", "am_heavyrain", "am_thunder_storm", "am_thunder_lightning_au", "am_tropical_storm", "hurricane" };
static void SetWeather() { MISC::SET_WEATHER_TYPE(Joaat(kWeathers[S.weather]), TRUE, FALSE, TRUE, 0.0f, FALSE, FALSE); }

// ------------------------------------------------------------------------------------------ files beside the mod
static std::wstring MyFile(const wchar_t* name) { return std::wstring(g_dir) + L"\\" + name; }
static std::vector<std::string> ReadLines(const std::wstring& path)
{
    std::vector<std::string> out; char b[16384];
    if (FILE* f = _wfopen(path.c_str(), L"rb")) {
        while (fgets(b, sizeof b, f)) { std::string s = b; while (!s.empty() && (s.back() == '\n' || s.back() == '\r')) s.pop_back(); if (!s.empty() && s[0] != ';') out.push_back(s); }
        fclose(f);
    }
    return out;
}
static bool WriteLines(const std::wstring& path, const std::vector<std::string>& lines)      // through a temporary file: a crash keeps the old one
{
    std::wstring tmp = path + L".new"; FILE* f = _wfopen(tmp.c_str(), L"wb"); if (!f) return false;
    bool ok = true; for (auto& l : lines) ok = fprintf(f, "%s\r\n", l.c_str()) > 0 && ok;
    ok = fclose(f) == 0 && ok;
    return ok && MoveFileExW(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING);
}

// ------------------------------------------------------------------------------------------ teleport with landing
// Held above the target until the ground there has been streamed in, then put on it. At 150 m the game loads it.
static struct { bool on; std::wstring name; Vector3 at; DWORD until; } g_land;
static float HoldZ(Vector3 d) { return std::max(150.0f, d.z + 50.0f); }
static void LandAt(Vector3 at, const std::wstring& name)
{
    g_land.name = name; g_land.at = at; g_land.until = GetTickCount() + 8000; g_land.on = true;
    Place(Mover(), V3(at.x, at.y, HoldZ(at)));
}
static void LandTick()
{
    if (!g_land.on) return;
    Entity e = Mover(); Vector3 d = g_land.at; float z;
    STREAMING::REQUEST_COLLISION_AT_COORD(V3(d.x, d.y, HoldZ(d)));
    if (ENTITY::HAS_COLLISION_LOADED_AROUND_ENTITY(e) && GroundZ(d, &z)) {
        Place(e, V3(d.x, d.y, z + 1.0f)); g_land.on = false;
        wchar_t b[160]; _snwprintf_s(b, 160, _TRUNCATE, T(S_T_TELEPORTED), g_land.name.c_str()); Toast(b);
    } else if ((int)(GetTickCount() - g_land.until) > 0) {
        g_land.on = false;
        if (d.z > 1.0f) Place(e, V3(d.x, d.y, d.z + 1.0f)); else g_fallGuardUntil = GetTickCount() + 12000;
        Say({ L"The ground there did not load in time", L"Oradaki zemin zamanında yüklenmedi", L"Der Boden dort wurde nicht rechtzeitig geladen", L"El suelo de allí no se cargó a tiempo", L"Земля там не успела загрузиться" });
    } else Place(e, V3(d.x, d.y, HoldZ(d)));
}

// ------------------------------------------------------------------------------------------ walking on water
// Nine invisible 5 x 5 m blocks lie in a 3 x 3 grid around the player at the calm water level. Only blocks the
// player is not on are moved: the game takes a moved one underfoot for fast ground and throws the player.
namespace water {
static const UINT64 kBlock = 0x14FA14D4021F0FF4ull; static const float kCell = 4.5f, kFeet = 1.0f, kParked = 50.0f;
struct Block { Entity e = { 0, 0 }; int cx = 0, cy = 0; bool placed = false; };
static Block g[9]; static float top = 0.5f, level; static bool topKnown, on; static DWORD retryAt;
static bool Calm(Vector3 at, float* h) { static UINT64 b[2]; b[0] = 0; BOOL ok = WATER::GET_WATER_HEIGHT_NO_WAVES(at, (Any)b); memcpy(h, b, 4); return ok != FALSE; }
static void Move(Block& b, float x, float y, float z) { ENTITY::SET_ENTITY_COORDS_NO_OFFSET(b.e, V3(x, y, z), FALSE, FALSE, FALSE, 0.0f); }
static void Cell(Block& b, int cx, int cy) { b.cx = cx; b.cy = cy; b.placed = true; Move(b, cx * kCell, cy * kCell, level - top); }
static void Again() { for (auto& b : g) if (b.placed && Exists(b.e)) Cell(b, b.cx, b.cy); }
static void Clear() { for (auto& b : g) { Remove(b.e); b = Block(); } on = false; }
static void Tick(Entity p)
{
    Vector3 at = Coords(p); float h = 0;
    bool over = !PED::IS_PED_IN_ANY_VEHICLE(p, FALSE, FALSE, FALSE) && Calm(at, &h) && at.z > h - 2.0f && at.z < h + 3.0f;
    if (!over) {
        if (on) for (auto& b : g) if (Exists(b.e)) { b.placed = false; Move(b, at.x, at.y, at.z - kParked); }
        on = false; return;
    }
    if (!on || fabsf(h - level) > 0.5f) { level = h; Again(); }
    on = true;
    for (auto& b : g) if (!Exists(b.e)) {                                      // one new block per frame
        if ((int)(GetTickCount() - retryAt) < 0) break;
        b = Block();
        if (!spawnObject(kBlock, V3(at.x, at.y, at.z - kParked), &b.e)) { b = Block(); retryAt = GetTickCount() + 30000; break; }
        ENTITY::FREEZE_ENTITY_POSITION(b.e, TRUE); ENTITY::SET_ENTITY_VISIBLE(b.e, FALSE);
        break;
    }
    int px = (int)floorf(at.x / kCell + 0.5f), py = (int)floorf(at.y / kCell + 0.5f);
    for (int dy = -1; dy <= 1; ++dy) for (int dx = -1; dx <= 1; ++dx) {
        bool covered = false; for (auto& b : g) covered |= b.placed && b.cx == px + dx && b.cy == py + dy;
        if (!covered) for (auto& b : g) if (Exists(b.e) && !(b.placed && abs(b.cx - px) <= 1 && abs(b.cy - py) <= 1)) { Cell(b, px + dx, py + dy); break; }
    }
    bool swims = PED::IS_PED_SWIMMING(p) != 0;
    if (!topKnown && !swims && !PED::IS_PED_FALLING(p) && !PED::IS_PED_JUMPING(p) && !ENTITY::IS_ENTITY_IN_WATER(p) && ENTITY::GET_ENTITY_SPEED(p) <= 0.5f) {
        bool touches = false; for (auto& b : g) touches |= b.placed && Exists(b.e) && ENTITY::IS_ENTITY_TOUCHING_ENTITY(p, b.e);
        float t = at.z - kFeet - (level - top);                                // the block's real top, from the feet of the one standing on it
        if (touches && t >= 0.2f && t <= 1.0f) { top = t; topKnown = true; Again(); }
    }
    if (swims || (ENTITY::IS_ENTITY_IN_WATER(p) && at.z - kFeet < level - 0.8f))
        ENTITY::SET_ENTITY_COORDS_NO_OFFSET(p, V3(at.x, at.y, level + kFeet + 0.05f), FALSE, FALSE, FALSE, 0.0f);
}
}

// ------------------------------------------------------------------------------------------ spawning
enum { K_VEHICLE, K_PED, K_OBJECT };
template <typename F> static void EachModel(F f)
{
    auto shelf = [&](const SpawnShelf& s, int kind) { for (int g = 0; g < s.count; ++g) for (int i = 0; i < s.groups[g].count; ++i) f(s.groups[g].models[i], kind); };
    shelf(kVehicles, K_VEHICLE); shelf(kPeds, K_PED); for (auto& s : kProps) shelf(s, K_OBJECT);
}
static const SpawnModel* ModelOf(UINT64 key, int* kind) { const SpawnModel* r = nullptr; EachModel([&](const SpawnModel& m, int k) { if (!r && m.key == key) { r = &m; *kind = k; } }); return r; }

struct LiveProp { Entity e; UINT64 key; const char* name; };
static std::vector<LiveProp> g_props; static int g_prop = -1;                  // the prop editor's; g_prop = the one being edited
static std::vector<UINT64> g_favs, g_recent;
static void SaveFavs() { std::vector<std::string> l; char b[32]; for (UINT64 k : g_favs) { sprintf(b, "%016llX", k); l.push_back(b); } WriteLines(MyFile(L"favourites.txt"), l); }

static Entity Spawn(int kind, const SpawnModel& m)
{
    Entity p = Player(), e = { 0, 0 }; float h = ENTITY::GET_ENTITY_HEADING(p);
    Vector3 at = ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(p, V3(0, 5, 0)); std::wstring name = Wide(m.name);
    BOOL ok = kind == K_VEHICLE ? spawnVehicle(m.key, at, h, &e) : kind == K_PED ? spawnPed(m.key, at, h + 180.0f, &e) : spawnObject(m.key, at, &e);
    if (!ok) { SayF(kRefused, name.c_str()); return { 0, 0 }; }
    if (kind == K_VEHICLE && t_sitInSpawned) PED::SET_PED_INTO_VEHICLE(p, e, -1);
    SayF({ L"Spawned: %ls", L"Oluşturuldu: %ls", L"Erzeugt: %ls", L"Generado: %ls", L"Создано: %ls" }, name.c_str());
    Hold hold;
    if (kind == K_OBJECT) { g_props.push_back({ e, m.key, m.name }); g_prop = (int)g_props.size() - 1; }
    g_recent.erase(std::remove(g_recent.begin(), g_recent.end(), m.key), g_recent.end()); g_recent.insert(g_recent.begin(), m.key);
    if (g_recent.size() > 20) g_recent.resize(20);
    g_refresh = 1;
    return e;
}
static Item SpawnItem(const SpawnModel* m, int kind)
{
    std::wstring n = Wide(m->name);
    Item i = Named(n, [m, kind] { Spawn(kind, *m); }, L"spawn " + n);
    i.favKey = m->key;
    if (kind != K_PED) { i.prevKind = kind == K_VEHICLE ? 1 : 2; i.prevName = m->name; }                                                         // Num / keeps it as a favourite
    return i;
}
static int ShelfPage(const SpawnShelf& s, const std::wstring& name, int kind, int parent)
{
    int shelf = AddPage(name, parent); std::vector<Item> links;
    for (int g = 0; g < s.count; ++g) {
        const SpawnGroup* grp = &s.groups[g];
        links.push_back(To(Wide(grp->title), AddPage(Wide(grp->title), shelf, {}, [grp, kind](Page& p) { if (p.items.empty()) for (int i = 0; i < grp->count; ++i) p.items.push_back(SpawnItem(&grp->models[i], kind)); })));
    }
    g_pages[shelf].items = std::move(links);
    return shelf;
}

// ---- prop editor and prop sets (props\<name>.txt: model key, position, rotation in degrees)
static LiveProp* EditedProp()
{
    if (g_prop >= 0 && g_prop < (int)g_props.size() && Exists(g_props[g_prop].e)) return &g_props[g_prop];
    Say({ L"Pick a prop first", L"Önce bir nesne seç", L"Wähle zuerst ein Objekt", L"Elige primero un objeto", L"Сначала выберите объект" }); return nullptr;
}
static void MoveProp(int axis, int dir)
{
    LiveProp* p = EditedProp(); if (!p) return;
    Vector3 c = Coords(p->e); (axis == 0 ? c.x : axis == 1 ? c.y : c.z) += kMoveSteps[S.moveStep] * dir;
    ENTITY::FREEZE_ENTITY_POSITION(p->e, TRUE); Place(p->e, c);
}
static void TurnProp(int axis, int dir)
{
    LiveProp* p = EditedProp(); if (!p) return;
    Vector3 r = ENTITY::GET_ENTITY_ROTATION(p->e, 2); (axis == 0 ? r.x : axis == 1 ? r.y : r.z) += kTurnSteps[S.turnStep] * kRad * dir;
    ENTITY::FREEZE_ENTITY_POSITION(p->e, TRUE); ENTITY::SET_ENTITY_ROTATION(p->e, r, 2, TRUE);
}
static void PruneProps()
{
    Hold h; for (size_t i = 0; i < g_props.size();) if (Exists(g_props[i].e)) ++i; else { g_props.erase(g_props.begin() + i); if (g_prop >= (int)i) --g_prop; }
}
static std::wstring SetsDir() { return MyFile(L"props"); }
static void SavePropSet()
{
    PruneProps();
    if (g_props.empty()) { Say({ L"No props to save", L"Kaydedilecek nesne yok", L"Keine Objekte zum Speichern", L"No hay objetos que guardar", L"Нет объектов для сохранения" }); return; }
    std::vector<std::string> l; char b[200];
    for (auto& p : g_props) { Vector3 c = Coords(p.e), r = ENTITY::GET_ENTITY_ROTATION(p.e, 2); sprintf(b, "%016llX %.3f %.3f %.3f %.2f %.2f %.2f", p.key, c.x, c.y, c.z, r.x / kRad, r.y / kRad, r.z / kRad); l.push_back(b); }
    CreateDirectoryW(SetsDir().c_str(), nullptr);
    wchar_t name[32]; int n = 1; do swprintf(name, 32, L"Set %d.txt", n++); while (GetFileAttributesW((SetsDir() + L"\\" + name).c_str()) != INVALID_FILE_ATTRIBUTES);
    if (WriteLines(SetsDir() + L"\\" + name, l)) SayF({ L"%d props saved as %ls", L"%d nesne kaydedildi: %ls", L"%d Objekte gespeichert als %ls", L"%d objetos guardados como %ls", L"Объектов сохранено: %d, файл %ls" }, (int)l.size(), name);
    else Say({ L"The file could not be written", L"Dosya yazılamadı", L"Die Datei konnte nicht geschrieben werden", L"No se pudo escribir el archivo", L"Не удалось записать файл" });
    g_refresh = 1;
}
static void LoadPropSet(const std::wstring& file)
{
    int made = 0, all = 0;
    for (auto& l : ReadLines(SetsDir() + L"\\" + file)) {
        UINT64 key; Vector3 c = {}, r = {}; int kind = -1; ++all;
        if (sscanf(l.c_str(), "%llx %f %f %f %f %f %f", &key, &c.x, &c.y, &c.z, &r.x, &r.y, &r.z) != 7 || !isfinite(c.x + c.y + c.z + r.x + r.y + r.z)) continue;
        const SpawnModel* m = ModelOf(key, &kind); Entity e = { 0, 0 };
        if (!m || kind != K_OBJECT || !spawnObject(key, c, &e)) continue;
        ENTITY::FREEZE_ENTITY_POSITION(e, TRUE); Place(e, c); ENTITY::SET_ENTITY_ROTATION(e, V3(r.x * kRad, r.y * kRad, r.z * kRad), 2, TRUE);
        Hold h; g_props.push_back({ e, key, m->name }); ++made;
    }
    SayF({ L"%d of %d props placed", L"%d / %d nesne yerleştirildi", L"%d von %d Objekten platziert", L"%d de %d objetos colocados", L"Размещено объектов: %d из %d" }, made, all);
    g_refresh = 1;
}

// ---- garage: the vehicle's model with every part it has
struct Car { UINT64 key; std::vector<UINT32> parts; };
static std::vector<Car> g_garage;
static void SaveGarage()
{
    std::vector<std::string> l; char b[24];
    for (auto& c : g_garage) { sprintf(b, "%016llX", c.key); std::string s = b; for (UINT32 p : c.parts) { sprintf(b, " %08X", p); s += b; } l.push_back(s); }
    WriteLines(MyFile(L"garage.txt"), l);
}
static std::vector<UINT32> PartsOf(Entity v)
{
    std::vector<UINT32> p(512); int n = getVehicleParts(v, p.data(), (int)p.size());
    p.resize(n < 0 ? 0 : std::min(n, 512)); return p;
}
static void KeepCar()
{
    Entity v = NeedVehicle(); if (!v.valid()) return;
    int kind = -1; UINT64 key = invoke<UINT64>(0x6DEF2C9A2589560Cull, v); const SpawnModel* m = ModelOf(key, &kind);   // GET_ENTITY_MODEL, all 64 bits
    if (!m || kind != K_VEHICLE) { Say({ L"This vehicle cannot be saved", L"Bu araç kaydedilemiyor", L"Dieses Fahrzeug kann nicht gespeichert werden", L"Este vehículo no se puede guardar", L"Этот транспорт нельзя сохранить" }); return; }
    Car c = { key, PartsOf(v) };
    { Hold h; g_garage.push_back(c); } SaveGarage(); g_refresh = 1;
    SayF({ L"Saved: %ls (%d parts)", L"Kaydedildi: %ls (%d parça)", L"Gespeichert: %ls (%d Teile)", L"Guardado: %ls (%d piezas)", L"Сохранено: %ls (деталей: %d)" }, Wide(m->name).c_str(), (int)c.parts.size());
}
static void CallCar(size_t i)
{
    Car c; { Hold h; if (i >= g_garage.size()) return; c = g_garage[i]; }
    int kind = -1; const SpawnModel* m = ModelOf(c.key, &kind); if (!m || kind != K_VEHICLE) return;
    Entity e = Spawn(K_VEHICLE, *m); if (!e.valid() || c.parts.empty()) return;
    WAIT(200);
    for (UINT32 p : PartsOf(e)) if (std::find(c.parts.begin(), c.parts.end(), p) == c.parts.end()) removeVehiclePart(e, p);
    for (UINT32 p : c.parts) addVehiclePart(e, p);
}

// ---- saved places
struct Spot { float x, y, z; };
static std::vector<Spot> g_spots;
static void SaveSpots() { std::vector<std::string> l; char b[100]; for (auto& s : g_spots) { sprintf(b, "%.2f %.2f %.2f", s.x, s.y, s.z); l.push_back(b); } WriteLines(MyFile(L"places.txt"), l); }

static void LoadFiles()
{
    for (auto& l : ReadLines(MyFile(L"favourites.txt"))) if (UINT64 k = strtoull(l.c_str(), nullptr, 16)) g_favs.push_back(k);
    for (auto& l : ReadLines(MyFile(L"places.txt"))) { Spot s; if (sscanf(l.c_str(), "%f %f %f", &s.x, &s.y, &s.z) == 3 && isfinite(s.x + s.y + s.z)) g_spots.push_back(s); }
    for (auto& l : ReadLines(MyFile(L"garage.txt"))) {
        char* at; Car c = { strtoull(l.c_str(), &at, 16), {} };
        while (*at) { char* end; UINT32 p = strtoul(at, &end, 16); if (end == at) break; if (p) c.parts.push_back(p); at = end; }
        if (c.key) g_garage.push_back(c);
    }
}

// ------------------------------------------------------------------------------------------ story
static std::string Flow(const char* line) { static char out[65536]; out[0] = 0; flowRun(line, out, sizeof out); return out; }
static void SayFlow(const std::string& t) { shviLog(("story: " + t).c_str()); std::string s = t.substr(0, 150); Toast(Wide(s.c_str()).c_str(), 9000); }
static std::vector<const StoryMission*> g_offers; static int g_offersState;    // 0 asking, 1 read, -1 no answer
static void ReadOffers()
{
    static UINT32 ids[5000]; int n = getFlowActiveNodes(ids, 5000); std::vector<const StoryMission*> o;
    for (auto& m : kStory) if (*m.title && std::find(ids, ids + std::max(0, std::min(n, 5000)), m.node) != ids + std::max(0, std::min(n, 5000))) o.push_back(&m);
    { Hold h; g_offers = o; g_offersState = n < 0 ? -1 : 1; } g_refresh = 1;
}
static INT64 Cash() { return INVENTORY::_INVENTORY_GET_INVENTORY_ITEM_COUNT_WITH_ITEMID(INVENTORY::_INVENTORY_GET_INVENTORY_ID_FROM_PED(Player()), 0x7C407083, TRUE); }   // story cash is an inventory item

// ---- player model by name: the ped is made here, trainer.cpp's ModelTick switches to it
static void Become(const SpawnModel* m)
{
    if (g_pedMade.state) return;
    if (MyVehicle().valid()) { Say({ L"Get out of the vehicle first", L"Önce araçtan in", L"Steig zuerst aus", L"Baja primero del vehículo", L"Сначала выйдите из транспорта" }); return; }
    Entity p = Player(), e = { 0, 0 }; Vector3 at = ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(p, V3(0, 1.5f, 0));
    holdGameSaves(600000); std::wstring name = Wide(m->name);
    if (!spawnPed(m->key, at, ENTITY::GET_ENTITY_HEADING(p), &e)) { SayF(kRefused, name.c_str()); return; }
    g_modelName = name; g_pedMade.ref = e; g_pedMade.at = GetTickCount(); InterlockedExchange(&g_pedMade.state, 2);
}

// ------------------------------------------------------------------------------------------ pictures
// The picture of the highlighted vehicle, object or weapon beside the menu, from a "previews" folder beside the
// trainer (or "VicePreviews", the layout of ViceMenu's picture pack: vehicles\<model>, props\<model>,
// weapons\<key in hex>, as .webp, .png or .jpg). None ship with the trainer.
static struct { float x, y, w; int kind; UINT64 key; const char* name; } g_pic;   // under g_dataLock
static void NotePreview(float x, float y, float w)                        // menu thread
{
    Hold h; g_pic.x = x; g_pic.y = y; g_pic.w = w; g_pic.kind = 0;
    if (!w || !g_open || g_page < 0 || g_sel >= (LONG)g_pages[g_page].items.size()) return;
    const Item& it = g_pages[g_page].items[g_sel]; g_pic.kind = it.prevKind; g_pic.key = it.prevKey; g_pic.name = it.prevName;
}
static void PictureTick()
{
    static int folder = -1; static std::wstring root; static std::map<std::pair<int, UINT64>, int> ids;
    if (folder < 0) {
        folder = 0;
        for (const wchar_t* n : { L"previews", L"VicePreviews" }) { DWORD a = GetFileAttributesW(MyFile(n).c_str()); if (a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY)) { root = MyFile(n); folder = 1; break; } }
    }
    if (!folder) return;
    decltype(g_pic) p; { Hold h; p = g_pic; }
    if (!p.kind || !p.w) return;
    UINT64 id = p.kind == 3 ? p.key : (UINT64)(uintptr_t)p.name;
    auto at = ids.find({ p.kind, id }); int tex = -1;
    if (at != ids.end()) tex = at->second;
    else {
        wchar_t stem[300];
        if (p.kind == 3) swprintf(stem, 300, L"%ls\\weapons\\%08x", root.c_str(), (unsigned)p.key);
        else swprintf(stem, 300, L"%ls\\%ls\\%hs", root.c_str(), p.kind == 1 ? L"vehicles" : L"props", p.name);
        for (const wchar_t* ext : { L".webp", L".png", L".jpg" }) {
            std::wstring f = std::wstring(stem) + ext;
            if (GetFileAttributesW(f.c_str()) != INVALID_FILE_ATTRIBUTES) { tex = createTexture(Utf8(f.c_str()).c_str()); break; }
        }
        ids[{ p.kind, id }] = tex;                                        // a missing picture is looked for once
    }
    if (tex >= 0) { drawRect(p.x, p.y, p.w, 0.004f, 0xFF5CA8FF); drawImage(tex, p.x, p.y + 0.004f, p.w, 0.0f, 1.0f); }
}

// ------------------------------------------------------------------------------------------ every frame
static void ShowTexts()
{
    char b[120];
    if (S.showPos) { Vector3 c = Coords(Mover()); sprintf(b, "%.1f  %.1f  %.1f", c.x, c.y, c.z); drawText(b, 0.5f, 0.02f, 0.022f, 0xFFFFFFFF, 1); }
    if (S.showSpeed && MyVehicle().valid()) { sprintf(b, "%.0f km/h", ENTITY::GET_ENTITY_SPEED(MyVehicle()) * 3.6f); drawText(b, 0.97f, 0.88f, 0.045f, 0xFFFFFFFF, 2); }
}
static void Repair(Entity v)
{
    VEHICLE::SET_VEHICLE_FIXED(v); VEHICLE::SET_VEHICLE_ENGINE_HEALTH(v, 1000.0f); VEHICLE::SET_VEHICLE_BODY_HEALTH(v, 1000.0f);
    VEHICLE::SET_VEHICLE_PETROL_TANK_HEALTH(v, 1000.0f); VEHICLE::SET_VEHICLE_DIRT_LEVEL(v, 0.0f);
}
static void LuaTick();
static void ExtrasTick()
{
    RunJobs(); LuaTick();
    Entity p = Player(); if (!p.valid()) return;
    static bool jumped; static DWORD slow; static bool held;
    ShowTexts(); LandTick(); PictureTick();
    if (S.fastRun) PED::SET_PED_MOVE_RATE_OVERRIDE(p, kRates[S.runRate]);
    if (S.traffic != 4) { float d = kDensity[S.traffic]; VEHICLE::SET_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME(d); VEHICLE::SET_RANDOM_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME(d); VEHICLE::SET_PARKED_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME(d); }
    if (S.peds != 4) { PED::SET_PED_DENSITY_MULTIPLIER_THIS_FRAME(kDensity[S.peds]); PED::SET_SCENARIO_PED_DENSITY_MULTIPLIER_THIS_FRAME(kDensity[S.peds]); }
    if (S.timeScale) MISC::SET_TIME_SCALE(kScales[S.timeScale]);
    if (S.flee) PLAYER::SET_ALL_RANDOM_PEDS_FLEE_THIS_FRAME(p);
    if (t_neverWanted) { PLAYER::CLEAR_PLAYER_WANTED_LEVEL(p); PLAYER::_SET_DISABLE_PLAYER_WANTED_LEVEL(p, TRUE); }
    if (S.superJump) { bool j = PED::IS_PED_JUMPING(p) != 0; if (j && !jumped) Launch(p, 8.0f, 16.0f); jumped = j; }
    if (S.waterWalk) water::Tick(p);
    if ((S.explosive || S.oneShot) && PED::IS_PED_SHOOTING(p)) {
        static Entity hit; hit = { 0, 0 };
        if (PLAYER::GET_ENTITY_PLAYER_IS_FREE_AIMING_AT(PLAYER::GET_PLAYER_INDEX(), (Any)&hit) && hit.valid()) {
            if (S.oneShot && ENTITY::IS_ENTITY_A_PED(hit)) ENTITY::SET_ENTITY_HEALTH(hit, 0, p, FALSE, FALSE);
            if (S.explosive) FIRE::ADD_EXPLOSION(Coords(hit), 2, 1.0f, TRUE, FALSE, 0.5f);
        }
    }
    if (S.power) { Entity v = MyVehicle(); if (v.valid()) VEHICLE::SET_VEHICLE_CHEAT_POWER_INCREASE(v, kPower[S.power]); }

    // A save made as another model loads as the other lead, so the game's saves wait until the player is back.
    if (g_swapped || g_pedMade.state) {
        held = true;
        if (g_swapped && GetTickCount() - g_swappedAt > 3000 && CharacterOf(p)) { g_swapped = false; dropHeldSaves(4); DeletePed(&g_tempPed); }   // the game switched by itself (a load, a mission)
        else { UINT32 w = holdGameSaves(600000); if (g_swapped && w && w != 0xFFFFFFFF && !MyVehicle().valid()) BackToOwnPed(false); }
    } else if (held) { held = false; holdGameSaves(0); }

    if (GetTickCount() - slow < 500) return;                                    // the game's scripts undo these now and then
    slow = GetTickCount();
    if (t_neverWanted) PLAYER::SET_MAX_WANTED_LEVEL(0);
    if (S.policeIgnore) PLAYER::SET_POLICE_IGNORE_PLAYER(p, TRUE);
    if (S.everyoneIgnore) PLAYER::SET_EVERYONE_IGNORE_PLAYER(p, TRUE);
    if (S.noRagdoll) PED::SET_PED_CAN_RAGDOLL(p, FALSE);
    if (S.invisible) ENTITY::SET_ENTITY_VISIBLE(p, FALSE);
    if (S.freeze) ENTITY::FREEZE_ENTITY_POSITION(p, TRUE);
    if (S.clip) WEAPON::SET_PED_INFINITE_AMMO_CLIP(p, TRUE);
    if (S.seatbelt) PED::SET_PED_CAN_BE_KNOCKED_OFF_VEHICLE(p, 1);
    if (S.vehGod || S.vehRepair || S.vehInvisible) {
        Entity v = MyVehicle();
        if (v.valid()) {
            if (S.vehGod) { ENTITY::SET_ENTITY_INVINCIBLE(v, TRUE); VEHICLE::SET_VEHICLE_CAN_BE_VISIBLY_DAMAGED(v, FALSE); VEHICLE::SET_VEHICLE_TYRES_CAN_BURST(v, FALSE); }
            if (S.vehRepair) Repair(v);
            if (S.vehInvisible) ENTITY::SET_ENTITY_VISIBLE(v, FALSE);
        }
    }
    if (S.clockSync) { SYSTEMTIME t; GetLocalTime(&t); CLOCK::SET_CLOCK_TIME(t.wHour, t.wMinute, t.wSecond, FALSE); }
    if (S.holdWeather) SetWeather();
    if (S.noCops) PED::SET_CREATE_RANDOM_COPS(FALSE);
    if (S.noTrains) VEHICLE::SET_RANDOM_TRAINS(FALSE);
    if (S.noBoats) VEHICLE::SET_RANDOM_BOATS(FALSE);
}

// ------------------------------------------------------------------------------------------ keys, hotkeys, pad
static int g_menuKey = VK_F4; static bool g_pad = true;
static std::map<int, std::wstring> g_hotkeys;                                  // key -> item id; menu thread only
static int g_capture; static std::wstring g_captureId;                         // 1 = the menu key, 2 = a hotkey for g_captureId
static std::string g_query; static volatile LONG g_typing;                     // the search page is open
static volatile LONG g_padPress;                                               // set by the script, taken by the menu thread
enum { PAD_UP = 1, PAD_DOWN = 2, PAD_LEFT = 4, PAD_RIGHT = 8, PAD_OK = 16, PAD_BACK = 32, PAD_OPEN = 64 };
static int g_searchPage = -1;

static std::wstring KeyName(int vk)
{
    if (vk >= VK_F1 && vk <= VK_F24) return L"F" + std::to_wstring(vk - VK_F1 + 1);
    UINT sc = MapVirtualKeyW(vk, MAPVK_VK_TO_VSC); wchar_t b[64] = L"";
    bool ext = vk == VK_INSERT || vk == VK_DELETE || vk == VK_HOME || vk == VK_END || vk == VK_PRIOR || vk == VK_NEXT || vk == VK_DIVIDE || (vk >= VK_LEFT && vk <= VK_DOWN);
    if (sc && GetKeyNameTextW((LONG)(sc << 16 | (ext ? 1 << 24 : 0)), b, 64)) return b;
    swprintf(b, 64, L"0x%02X", vk); return b;
}
static std::wstring IniFile() { return MyFile(L"NativeTrainerVI.ini"); }
static void LoadKeys()
{
    int k = GetPrivateProfileIntW(L"keys", L"menu", VK_F4, IniFile().c_str()); if (k > 7 && k < 255) g_menuKey = k;
    g_pad = GetPrivateProfileIntW(L"keys", L"pad", 1, IniFile().c_str()) != 0;
    static wchar_t all[32768]; GetPrivateProfileSectionW(L"hotkeys", all, 32768, IniFile().c_str());
    for (wchar_t* l = all; *l; l += wcslen(l) + 1) { wchar_t* eq = wcschr(l, L'='); if (!eq) continue; int vk = (int)wcstol(l, nullptr, 0); if (vk > 7 && vk < 255) g_hotkeys[vk] = eq + 1; }
}
static void KeepHotkey(int vk, const std::wstring& id)
{
    for (auto it = g_hotkeys.begin(); it != g_hotkeys.end();) if (it->second == id) { WritePrivateProfileStringW(L"hotkeys", std::to_wstring(it->first).c_str(), nullptr, IniFile().c_str()); it = g_hotkeys.erase(it); } else ++it;
    if (vk) { g_hotkeys[vk] = id; WritePrivateProfileStringW(L"hotkeys", std::to_wstring(vk).c_str(), id.c_str(), IniFile().c_str()); }
    g_refresh = 1;
}
static void PadTick()
{
    static WORD was; static DWORD repeatAt; static bool used;
    VhPad p; if (!g_pad || !getPadState(&p)) { was = 0; return; }
    WORD now = p.buttons, fresh = (WORD)(now & ~was); was = now; DWORD t = GetTickCount(); LONG out = 0;
    if ((now & XINPUT_GAMEPAD_RIGHT_SHOULDER) && (fresh & XINPUT_GAMEPAD_DPAD_RIGHT)) { InterlockedOr(&g_padPress, PAD_OPEN); used = true; blockGameInput(VH_BLOCK_PAD_NAV); return; }
    if (!g_open) { used = false; return; }
    if (now) used = true;
    if (used) blockGameInput(VH_BLOCK_PAD_NAV);                                 // the menu's buttons do nothing in the game meanwhile
    WORD dirs = now & (XINPUT_GAMEPAD_DPAD_UP | XINPUT_GAMEPAD_DPAD_DOWN | XINPUT_GAMEPAD_DPAD_LEFT | XINPUT_GAMEPAD_DPAD_RIGHT);
    if (fresh & dirs) repeatAt = t + 350;
    else if (dirs && (int)(t - repeatAt) >= 0) { fresh |= dirs; repeatAt = t + 45; }
    if (fresh & XINPUT_GAMEPAD_DPAD_UP) out |= PAD_UP; if (fresh & XINPUT_GAMEPAD_DPAD_DOWN) out |= PAD_DOWN;
    if (fresh & XINPUT_GAMEPAD_DPAD_LEFT) out |= PAD_LEFT; if (fresh & XINPUT_GAMEPAD_DPAD_RIGHT) out |= PAD_RIGHT;
    if (fresh & XINPUT_GAMEPAD_A) out |= PAD_OK; if (fresh & XINPUT_GAMEPAD_B) out |= PAD_BACK;
    if (out) InterlockedOr(&g_padPress, out);
}
// While the menu is open its keys do nothing in the game (the arrows would open the phone), and while a name is typed none does.
static void BlockKeys()
{
    if (!g_open || !g_focus) return;
    if (g_typing) blockGameInput(VH_BLOCK_KEYBOARD);
    for (int vk : { VK_UP, VK_DOWN, VK_LEFT, VK_RIGHT, VK_RETURN, VK_BACK, VK_PRIOR, VK_NEXT, VK_NUMPAD0, VK_NUMPAD2, VK_NUMPAD3, VK_NUMPAD4, VK_NUMPAD5, VK_NUMPAD6, VK_NUMPAD8, VK_NUMPAD9, VK_ADD, VK_SUBTRACT, VK_DIVIDE }) blockGameKey(vk);
}


// ------------------------------------------------------------------------------------------ Lua mods
// scripts\<mod>\main.lua beside the trainer, run as ViceMenu runs them (docs/LUA-API.md). The host lives on the script
// thread (luagame.cpp); the menu thread sees its pages through g_lua, a copy made under g_dataLock, and fixed page
// slots: a mod page is shown in slot k, its toggles and choices are kept in g_luaOn / g_luaVal.
enum { LUA_SLOTS = 64, LUA_ROWS = 500 };
static std::vector<lb::ModView> g_lua; static uint32_t g_luaGen;
static std::vector<std::pair<int, int>> g_luaSlotOf;                           // slot -> (mod, page)
static int g_luaRoot = -1, g_luaSlot[LUA_SLOTS]; static bool g_luaOn[LUA_SLOTS][LUA_ROWS]; static int g_luaVal[LUA_SLOTS][LUA_ROWS];
static volatile LONG g_luaReload = 1, g_luaOpenSlot = -1, g_luaBack;            // requests: script -> menu thread
static std::string g_askTitle, g_askText; static int g_askPage = -1; static volatile LONG g_askOpen;
static const Tx kLuaMods = { L"Lua mods", L"Lua modları", L"Lua-Mods", L"Mods de Lua", L"Lua-моды" };

static int LuaSlot(int mod, int page)                                          // under g_dataLock
{
    for (size_t k = 0; k < g_luaSlotOf.size(); ++k) if (g_luaSlotOf[k].first == mod && g_luaSlotOf[k].second == page) return (int)k;
    return -1;
}
static void LuaRootBuild(Page& p)
{
    Hold h; p.items.clear();
    for (size_t m = 0; m < g_lua.size(); ++m) {
        const lb::ModView& v = g_lua[m]; std::wstring label = Wide(v.label.c_str()); int k = LuaSlot((int)m, 0);
        if (!v.on) p.items.push_back(Note(label + Tr({ L": off (", L": kapalı (", L": aus (", L": apagado (", L": выключен (" }) + Wide(v.error.substr(0, 70).c_str()) + L")"));
        else if (k < 0) p.items.push_back(Note(label + Tr({ L": running, no page", L": çalışıyor, sayfası yok", L": läuft, keine Seite", L": funcionando, sin página", L": работает, без страницы" })));
        else p.items.push_back(To(label, g_luaSlot[k]));
    }
    if (g_lua.empty()) p.items.push_back(Note(Tr({ L"No Lua mods: each goes in scripts\\<name>\\main.lua beside the trainer", L"Lua modu yok: her biri trainer'ın yanındaki scripts\\<ad>\\main.lua dosyasına konur", L"Keine Lua-Mods: jede kommt nach scripts\\<Name>\\main.lua neben dem Trainer", L"No hay mods de Lua: cada uno va en scripts\\<nombre>\\main.lua junto al trainer", L"Нет Lua-модов: каждый кладётся в scripts\\<имя>\\main.lua рядом с трейнером" })));
    p.items.push_back(Act({ L"Reload Lua mods", L"Lua modlarını yeniden yükle", L"Lua-Mods neu laden", L"Recargar mods de Lua", L"Перезагрузить Lua-моды" }, [] { g_luaReload = 1; }));
}
static void LuaSlotBuild(int k, Page& p)
{
    Hold h; p.items.clear();
    if (k >= (int)g_luaSlotOf.size()) { p.name = Tr(kLuaMods); p.items.push_back(Note(Tr({ L"This page is gone (the mod was reloaded or turned off)", L"Bu sayfa artık yok (mod yeniden yüklendi ya da kapandı)", L"Diese Seite gibt es nicht mehr (Mod neu geladen oder aus)", L"Esta página ya no existe (el mod se recargó o se apagó)", L"Этой страницы больше нет (мод перезагружен или выключен)" }))); return; }
    int mi = g_luaSlotOf[k].first, pi = g_luaSlotOf[k].second; uint32_t gen = g_luaGen;
    const lb::ModView& m = g_lua[mi]; const lb::PageView& pv = m.pages[pi]; p.name = Wide(pv.title.c_str());
    std::wstring prefix = Wide(m.label.c_str()) + L": ";
    for (size_t r = 0; r < pv.rows.size() && r < LUA_ROWS; ++r) {
        const lb::Row& row = pv.rows[r]; std::wstring label = Wide(row.label.c_str()); size_t ii = r;
        auto use = [gen, mi, pi, ii](int v) { Run([gen, mi, pi, ii, v] { lb::Select(gen, mi, pi, ii, v); }); };
        Item it;
        switch (row.kind) {
        case lb::ROW_ACTION: it = Named(label, nullptr, prefix + label); it.run = [gen, mi, pi, ii] { lb::Select(gen, mi, pi, ii, 0); }; break;
        case lb::ROW_TOGGLE: it = Named(label, nullptr, prefix + label); it.toggle = &g_luaOn[k][r]; it.onToggle = [use](bool on) { use(on); }; break;
        case lb::ROW_CHOICE: {
            std::vector<std::wstring> o; for (auto& s : row.options) o.push_back(Wide(s.c_str()));
            it = Named(label, nullptr); it.choice = &g_luaVal[k][r]; it.options = o; it.onChoice = [gen, mi, pi, ii](int v) { lb::Select(gen, mi, pi, ii, v); }; break;
        }
        case lb::ROW_LINK: { int to = LuaSlot(mi, row.link); it = to >= 0 ? To(label, g_luaSlot[to]) : Note(label); break; }
        default: it = Note(label); break;
        }
        p.items.push_back(it);
    }
    if (pv.rows.size() > LUA_ROWS) p.items.push_back(Note(L"..."));
    if (p.items.empty()) p.items.push_back(Note(Tr({ L"(empty)", L"(boş)", L"(leer)", L"(vacía)", L"(пусто)" })));
}
static void LuaAskBuild(Page& p)
{
    Hold h; p.name = Wide(g_askTitle.c_str());
    p.items = { Note(Wide(g_askText.c_str()) + L"_"),
        Named(Tr({ L"Save", L"Kaydet", L"Speichern", L"Guardar", L"Сохранить" }), [] { std::string t; { Hold h; t = g_askText; } lb::Answer(t); InterlockedExchange(&g_luaBack, 1); }),
        Named(Tr({ L"Cancel", L"Vazgeç", L"Abbrechen", L"Cancelar", L"Отмена" }), [] { lb::CancelAsk(); InterlockedExchange(&g_luaBack, 1); }) };
}
static void ExtraLua()
{
    g_luaRoot = AddPage(Tr(kLuaMods), -1, {}, LuaRootBuild);
    for (int k = 0; k < LUA_SLOTS; ++k) g_luaSlot[k] = AddPage(Tr(kLuaMods), g_luaRoot, {}, [k](Page& p) { LuaSlotBuild(k, p); });
    g_askPage = AddPage(L"", g_luaRoot, {}, LuaAskBuild);
}
static int LuaChangeModel(uint64_t key)
{
    const SpawnModel* found = nullptr;
    for (int g = 0; g < kPeds.count && !found; ++g) for (int i = 0; i < kPeds.groups[g].count; ++i) if (kPeds.groups[g].models[i].key == key) { found = &kPeds.groups[g].models[i]; break; }
    if (!found || MyVehicle().valid() || g_pedMade.state) return 0;
    Become(found); return g_pedMade.state != 0;
}
static void LuaTick()                                                          // script thread, every frame
{
    static bool started;
    if (!started) {
        started = true; lb::Hooks h;
        h.notify = [](const std::string& t) { Toast(Wide(t.c_str()).c_str(), 5000); shviLog(("Lua: " + t).c_str()); };
        h.log = [](const std::string& t) { shviLog(t.c_str()); };
        h.changeModel = [](uint64_t key) { return LuaChangeModel(key) != 0; };
        h.backToOwn = [] { if (!g_swapped) return false; BackToOwnPed(false); return true; };
        lb::Init(h);
    }
    if (InterlockedExchange(&g_luaReload, 0)) {
        int total = 0, running = lb::LoadAll(MyFile(L"scripts"), &total);
        if (total) SayF({ L"Lua mods: %d of %d running", L"Lua modları: %d / %d çalışıyor", L"Lua-Mods: %d von %d laufen", L"Mods de Lua: %d de %d funcionando", L"Lua-моды: работают %d из %d" }, running, total);
    }
    lb::Frame();
    std::vector<lb::ModView> view;
    if (lb::TakeDirty(&view)) {
        Hold h; g_lua = std::move(view); g_luaGen = lb::Generation(); g_luaSlotOf.clear();
        for (size_t m = 0; m < g_lua.size(); ++m) for (size_t p = 0; p < g_lua[m].pages.size(); ++p) if (g_luaSlotOf.size() < LUA_SLOTS) g_luaSlotOf.push_back({ (int)m, (int)p });
        for (size_t k = 0; k < g_luaSlotOf.size(); ++k) {
            const lb::PageView& pv = g_lua[g_luaSlotOf[k].first].pages[g_luaSlotOf[k].second];
            for (size_t r = 0; r < pv.rows.size() && r < LUA_ROWS; ++r) { g_luaOn[k][r] = pv.rows[r].on; g_luaVal[k][r] = pv.rows[r].value; }
        }
        g_refresh = 1;
    }
    size_t mi, pi;
    if (lb::TakeOpen(&mi, &pi)) { Hold h; int k = LuaSlot((int)mi, (int)pi); if (k >= 0) InterlockedExchange(&g_luaOpenSlot, g_luaSlot[k]); }
    if (lb::TakeBack()) InterlockedExchange(&g_luaBack, 1);
    std::string title, start;
    if (lb::TakeAsk(&title, &start)) { { Hold h; g_askTitle = title; g_askText = start.substr(0, 40); } InterlockedExchange(&g_askOpen, 1); }
    // a mod's hotkeys, while the menu is closed and nothing is typed
    static bool was[256];
    for (int vk = 8; vk < 255; ++vk) {
        bool d = shviKeyDown(vk) != 0, p = d && !was[vk]; was[vk] = d;
        if (p && !g_open && !g_typing && vk != g_menuKey && lb::Bound(vk)) lb::Hotkey(vk);
    }
}

// ------------------------------------------------------------------------------------------ the pages
static void Add(int page, std::vector<Item> items) { for (auto& i : items) g_pages[page].items.push_back(std::move(i)); }
static int PageOf(int title) { for (int i = 0; i < (int)g_pages.size(); ++i) if (g_pages[i].title == title) return i; return 0; }

static void ExtraPlayer()
{
    Add(PageOf(S_PAGE_PLAYER), {
        Act({ L"Refill all health bars", L"Tüm can göstergelerini doldur", L"Alle Werte auffüllen", L"Rellenar todas las barras", L"Восстановить все показатели" }, [] {
            Entity p = Player(); ENTITY::SET_ENTITY_HEALTH(p, ENTITY::GET_ENTITY_MAX_HEALTH(p, FALSE), Entity{}, FALSE, FALSE);
            for (int i = 0; i < 6; ++i) { float m = PED::VI_GET_PED_VITAL_MAX(p, i); if (m > 0) PED::VI_SET_PED_VITAL(p, m, i); } }),
        Tog({ L"Police ignore you", L"Polis seni umursamasın", L"Polizei ignoriert dich", L"La policía te ignora", L"Полиция вас не замечает" }, &S.policeIgnore, [](bool on) { if (!on) PLAYER::SET_POLICE_IGNORE_PLAYER(Player(), FALSE); }),
        Tog({ L"Everyone ignores you", L"Kimse seni umursamasın", L"Alle ignorieren dich", L"Todos te ignoran", L"Никто вас не замечает" }, &S.everyoneIgnore, [](bool on) { if (!on) PLAYER::SET_EVERYONE_IGNORE_PLAYER(Player(), FALSE); }),
        Tog({ L"Never fall over", L"Hiç yere düşme", L"Nie hinfallen", L"No caerse nunca", L"Не падать" }, &S.noRagdoll, [](bool on) { if (!on) PED::SET_PED_CAN_RAGDOLL(Player(), TRUE); }),
        Tog({ L"Invisible", L"Görünmez ol", L"Unsichtbar", L"Invisible", L"Невидимость" }, &S.invisible, [](bool on) { if (!on) ENTITY::SET_ENTITY_VISIBLE(Player(), TRUE); }),
        Tog({ L"Freeze in place", L"Yerinde dondur", L"Auf der Stelle einfrieren", L"Congelar en el sitio", L"Замереть на месте" }, &S.freeze, [](bool on) { if (!on) ENTITY::FREEZE_ENTITY_POSITION(Player(), FALSE); }),
        Cho({ L"Wanted level to set", L"Ayarlanacak aranma seviyesi", L"Fahndungslevel zum Setzen", L"Nivel de búsqueda a poner", L"Уровень розыска" }, &S.wanted, { L"0", L"1", L"2", L"3", L"4", L"5" }),
        Act({ L"Set this wanted level", L"Bu aranma seviyesini ayarla", L"Dieses Fahndungslevel setzen", L"Poner este nivel de búsqueda", L"Установить этот уровень" }, [] {
            Entity p = Player(); PLAYER::CLEAR_PLAYER_WANTED_LEVEL(p); if (S.wanted > 0) PLAYER::VI_RAISE_PLAYER_WANTED_LEVEL(p, S.wanted); }),
        Act({ L"Show cash", L"Parayı göster", L"Geld anzeigen", L"Mostrar dinero", L"Показать деньги" }, [] { SayF({ L"Cash: $%lld", L"Para: $%lld", L"Geld: $%lld", L"Dinero: $%lld", L"Деньги: $%lld" }, Cash()); }),
        Act({ L"Add cash (+$250,000)", L"Para ekle (+250.000 $)", L"Geld hinzufügen (+250.000 $)", L"Añadir dinero (+250.000 $)", L"Добавить деньги (+250 000 $)" }, [] {
            INT64 was = Cash();
            if (!addStoryCash()) { Say({ L"The game's cash cheat did not run", L"Oyunun para hilesi çalışmadı", L"Der Geld-Cheat lief nicht", L"El truco de dinero no funcionó", L"Чит на деньги не сработал" }); return; }
            for (int i = 0; i < 40 && Cash() == was; ++i) WAIT(50);
            SayF({ L"Cash: $%lld -> $%lld", L"Para: $%lld -> $%lld", L"Geld: $%lld -> $%lld", L"Dinero: $%lld -> $%lld", L"Деньги: $%lld -> $%lld" }, was, Cash()); }),
    });
    Add(PageOf(S_PAGE_MOVE), {
        Tog({ L"Fast run", L"Hızlı koş", L"Schnell laufen", L"Correr rápido", L"Быстрый бег" }, &S.fastRun, [](bool on) { if (!on) PED::SET_PED_MOVE_RATE_OVERRIDE(Player(), 1.0f); }),
        Cho({ L"Run speed", L"Koşma hızı", L"Laufgeschwindigkeit", L"Velocidad al correr", L"Скорость бега" }, &S.runRate, Nums(kRates, 3, L"x%.2f")),
        Tog({ L"Super jump", L"Süper zıplama", L"Supersprung", L"Supersalto", L"Суперпрыжок" }, &S.superJump),
        Tog({ L"Walk on water", L"Suda yürü", L"Auf dem Wasser gehen", L"Caminar sobre el agua", L"Ходить по воде" }, &S.waterWalk, [](bool on) { if (!on) water::Clear(); }),
        Act({ L"Launch up", L"Havaya fırlat", L"Nach oben schleudern", L"Lanzar hacia arriba", L"Подбросить вверх" }, [] { g_fallGuardUntil = GetTickCount() + 10000; Launch(Player(), 0, 25.0f); }),
        Tog({ L"Show position", L"Konumu göster", L"Position anzeigen", L"Mostrar posición", L"Показывать координаты" }, &S.showPos),
        Tog({ L"Speedometer", L"Hız göstergesi", L"Tachometer", L"Velocímetro", L"Спидометр" }, &S.showSpeed),
    });
    Add(PageOf(S_PAGE_WEAPONS), {});
    // (the weapons page is fetched again below: AddPage moves g_pages)
    std::vector<Item> guns = {
        Tog({ L"Explosive bullets", L"Patlayan mermiler", L"Explosivgeschosse", L"Balas explosivas", L"Взрывные пули" }, &S.explosive),
        Tog({ L"One-shot kill", L"Tek atışta öldür", L"Ein Schuss tötet", L"Matar de un disparo", L"Убийство одним выстрелом" }, &S.oneShot),
        Tog({ L"Never reload", L"Şarjör değiştirme yok", L"Nie nachladen", L"No recargar nunca", L"Без перезарядки" }, &S.clip, [](bool on) { if (!on) WEAPON::SET_PED_INFINITE_AMMO_CLIP(Player(), FALSE); }),
        Act({ L"Give every weapon", L"Tüm silahları ver", L"Alle Waffen geben", L"Dar todas las armas", L"Выдать всё оружие" }, [] {
            int n = 0, all = 0; for (auto& g : kWeapons) if (g.every) for (int i = 0; i < g.count; ++i, ++all) n += giveWeapon(Player(), g.weapons[i].key) != 0;
            SayF({ L"%d of %d weapons given", L"%d / %d silah verildi", L"%d von %d Waffen gegeben", L"%d de %d armas entregadas", L"Выдано оружия: %d из %d" }, n, all); }),
    };
    int groups = AddPage(Tr({ L"Weapons by kind", L"Türüne göre silahlar", L"Waffen nach Art", L"Armas por tipo", L"Оружие по видам" }), PageOf(S_PAGE_WEAPONS));
    for (auto& g : kWeapons) {
        const WeaponGroup* grp = &g; std::wstring t = Wide(g.title);
        int pg = AddPage(t, groups, { Named(Tr({ L"Give all of these", L"Bunların hepsini ver", L"Alle davon geben", L"Dar todas estas", L"Выдать все эти" }), [grp] {
            int n = 0; for (int i = 0; i < grp->count; ++i) n += giveWeapon(Player(), grp->weapons[i].key) != 0;
            SayF({ L"%d of %d weapons given", L"%d / %d silah verildi", L"%d von %d Waffen gegeben", L"%d de %d armas entregadas", L"Выдано оружия: %d из %d" }, n, grp->count); }, L"give all " + t) });
        for (int i = 0; i < g.count; ++i) {
            const WeaponEntry* e = &g.weapons[i]; std::wstring n = Wide(e->name);
            Item it = Named(n, [e, n] { if (giveWeapon(Player(), e->key)) SayF({ L"Given: %ls", L"Verildi: %ls", L"Gegeben: %ls", L"Entregada: %ls", L"Выдано: %ls" }, n.c_str()); else SayF(kRefused, n.c_str()); }, L"weapon " + n);
            it.prevKind = 3; it.prevKey = e->key; g_pages[pg].items.push_back(it);
        }
        g_pages[groups].items.push_back(To(t, pg));
    }
    guns.push_back(To(g_pages[groups].name, groups));
    auto& w = g_pages[PageOf(S_PAGE_WEAPONS)].items;
    w.insert(w.begin() + std::min<size_t>(2, w.size()), guns.begin(), guns.end());
}

static void ExtraVehicle()
{
    auto veh = [](void (*f)(Entity)) { return [f] { Entity v = NeedVehicle(); if (v.valid()) f(v); }; };
    int page = AddPage(Tr({ L"My vehicle", L"Aracım", L"Mein Fahrzeug", L"Mi vehículo", L"Мой транспорт" }), -1);
    int looks = AddPage(Tr({ L"Paint, rims and looks", L"Boya, jant ve görünüm", L"Lack, Felgen und Aussehen", L"Pintura, llantas y aspecto", L"Краска, диски и внешний вид" }), page);
    int perf = AddPage(Tr({ L"Performance parts", L"Performans parçaları", L"Leistungsteile", L"Piezas de rendimiento", L"Детали производительности" }), page);
    int garage = AddPage(Tr({ L"Garage (saved vehicles)", L"Garaj (kayıtlı araçlar)", L"Garage (gespeicherte Fahrzeuge)", L"Garaje (vehículos guardados)", L"Гараж (сохранённый транспорт)" }), page);
    int forget = AddPage(Tr({ L"Remove from the garage", L"Garajdan sil", L"Aus der Garage entfernen", L"Quitar del garaje", L"Удалить из гаража" }), garage);
    static int lookAt[64], perfAt[16];
    auto slots = [&](const LookSlot* s, int n, int* at, int to) {
        for (int i = 0; i < n; ++i) {
            std::vector<std::wstring> o; const LookSlot* ls = &s[i];
            for (int k = 0; k < ls->count; ++k) o.push_back(ls->names && ls->names[k] ? Wide(ls->names[k]) : std::to_wstring(k + 1));
            std::wstring name = Wide(ls->title); Tx t = { { name.c_str(), name.c_str(), name.c_str(), name.c_str(), name.c_str() } };
            g_pages[to].items.push_back(Cho(t, &at[i], o, [ls](int k) { Entity v = NeedVehicle(); if (v.valid()) addVehiclePart(v, ls->ids[k]); }));
        }
    };
    static_assert(sizeof kLooks / sizeof kLooks[0] <= 64 && sizeof kPerf / sizeof kPerf[0] <= 16, "more part slots than expected");
    slots(kLooks, (int)(sizeof kLooks / sizeof kLooks[0]), lookAt, looks); slots(kPerf, (int)(sizeof kPerf / sizeof kPerf[0]), perfAt, perf);
    Add(page, {
        To(g_pages[looks].name, looks), To(g_pages[perf].name, perf), To(g_pages[garage].name, garage),
        Act({ L"Repair and clean", L"Onar ve temizle", L"Reparieren und reinigen", L"Reparar y limpiar", L"Починить и помыть" }, veh(Repair)),
        Tog({ L"Indestructible", L"Hasar almaz", L"Unzerstörbar", L"Indestructible", L"Неуязвимый транспорт" }, &S.vehGod, [](bool on) { Entity v = MyVehicle(); if (!on && v.valid()) { ENTITY::SET_ENTITY_INVINCIBLE(v, FALSE); VEHICLE::SET_VEHICLE_CAN_BE_VISIBLY_DAMAGED(v, TRUE); VEHICLE::SET_VEHICLE_TYRES_CAN_BURST(v, TRUE); } }),
        Tog({ L"Repair automatically", L"Otomatik onar", L"Automatisch reparieren", L"Reparar automáticamente", L"Автопочинка" }, &S.vehRepair),
        Cho({ L"Engine power", L"Motor gücü", L"Motorleistung", L"Potencia del motor", L"Мощность двигателя" }, &S.power, Nums(kPower, 6, L"x%.0f"), [](int i) { Entity v = MyVehicle(); if (!i && v.valid()) VEHICLE::SET_VEHICLE_CHEAT_POWER_INCREASE(v, 1.0f); }),
        Act({ L"Speed boost", L"Hız patlaması", L"Schub", L"Impulso de velocidad", L"Ускорение" }, veh([](Entity v) { VEHICLE::SET_VEHICLE_FORWARD_SPEED(v, ENTITY::GET_ENTITY_SPEED(v) + 15.0f, FALSE); })),
        Act({ L"Stop at once", L"Anında dur", L"Sofort anhalten", L"Detener al instante", L"Мгновенная остановка" }, veh([](Entity v) { VEHICLE::SET_VEHICLE_FORWARD_SPEED(v, 0.0f, FALSE); })),
        Act({ L"Vehicle jump", L"Araçla zıpla", L"Fahrzeugsprung", L"Salto del vehículo", L"Прыжок транспорта" }, veh([](Entity v) { Launch(v, ENTITY::GET_ENTITY_SPEED(v), 9.0f); })),
        Act({ L"Flip upright", L"Düz çevir", L"Aufrichten", L"Enderezar", L"Перевернуть на колёса" }, veh([](Entity v) { Vector3 r = ENTITY::GET_ENTITY_ROTATION(v, 2); ENTITY::SET_ENTITY_ROTATION(v, V3(0, 0, r.z), 2, TRUE); })),
        Act({ L"Fix tyres", L"Lastikleri onar", L"Reifen reparieren", L"Arreglar neumáticos", L"Починить шины" }, veh([](Entity v) { for (int t = 0; t < 8; ++t) VEHICLE::SET_VEHICLE_TYRE_FIXED(v, t); })),
        Act({ L"Open all doors", L"Tüm kapıları aç", L"Alle Türen öffnen", L"Abrir todas las puertas", L"Открыть все двери" }, veh([](Entity v) { for (int d = 0; d < 6; ++d) VEHICLE::SET_VEHICLE_DOOR_OPEN(v, d, FALSE, FALSE); })),
        Act({ L"Close all doors", L"Tüm kapıları kapat", L"Alle Türen schließen", L"Cerrar todas las puertas", L"Закрыть все двери" }, veh([](Entity v) { VEHICLE::SET_VEHICLE_DOORS_SHUT(v, FALSE); })),
        Act({ L"Lock doors", L"Kapıları kilitle", L"Türen verriegeln", L"Bloquear puertas", L"Запереть двери" }, veh([](Entity v) { VEHICLE::SET_VEHICLE_DOORS_LOCKED(v, 2); })),
        Act({ L"Unlock doors", L"Kilidi aç", L"Türen entriegeln", L"Desbloquear puertas", L"Отпереть двери" }, veh([](Entity v) { VEHICLE::SET_VEHICLE_DOORS_LOCKED(v, 1); })),
        Act({ L"Lights on", L"Farları aç", L"Licht an", L"Encender luces", L"Включить фары" }, veh([](Entity v) { VEHICLE::SET_VEHICLE_LIGHTS(v, 3); })),
        Act({ L"Lights normal", L"Farlar normal", L"Licht normal", L"Luces normales", L"Обычный режим фар" }, veh([](Entity v) { VEHICLE::SET_VEHICLE_LIGHTS(v, 0); })),
        Act({ L"Engine on", L"Motoru çalıştır", L"Motor starten", L"Encender motor", L"Завести двигатель" }, veh([](Entity v) { VEHICLE::SET_VEHICLE_ENGINE_ON(v, TRUE, TRUE, FALSE); })),
        Tog({ L"Never fall off bikes", L"Motordan hiç düşme", L"Nie vom Motorrad fallen", L"No caer nunca de la moto", L"Не падать с мотоцикла" }, &S.seatbelt, [](bool on) { if (!on) PED::SET_PED_CAN_BE_KNOCKED_OFF_VEHICLE(Player(), 0); }),
        Tog({ L"Invisible vehicle", L"Görünmez araç", L"Unsichtbares Fahrzeug", L"Vehículo invisible", L"Невидимый транспорт" }, &S.vehInvisible, [](bool on) { Entity v = MyVehicle(); if (!on && v.valid()) ENTITY::SET_ENTITY_VISIBLE(v, TRUE); }),
        Act({ L"Into the nearest vehicle", L"En yakın araca bin", L"Ins nächste Fahrzeug", L"Al vehículo más cercano", L"В ближайший транспорт" }, [] {
            Entity v = VEHICLE::GET_CLOSEST_VEHICLE(Coords(Player()), 50.0f, 0, 70);
            if (v.valid()) PED::SET_PED_INTO_VEHICLE(Player(), v, -1); else Say({ L"No vehicle within 50 m", L"50 m içinde araç yok", L"Kein Fahrzeug im Umkreis von 50 m", L"No hay vehículos a 50 m", L"Нет транспорта в радиусе 50 м" }); }),
        Act({ L"Next radio track", L"Sonraki radyo parçası", L"Nächster Radiotitel", L"Siguiente canción", L"Следующий трек" }, [] { AUDIO::SKIP_RADIO_FORWARD(); }),
        Act({ L"Blow up my vehicle", L"Aracımı patlat", L"Mein Fahrzeug sprengen", L"Explotar mi vehículo", L"Взорвать мой транспорт" }, veh([](Entity v) { VEHICLE::EXPLODE_VEHICLE(v, TRUE, FALSE, Entity{}); })),
    });
    auto carName = [](const Car& c) { int k; const SpawnModel* m = ModelOf(c.key, &k); wchar_t b[120]; swprintf(b, 120, Tr({ L"%ls (%d parts)", L"%ls (%d parça)", L"%ls (%d Teile)", L"%ls (%d piezas)", L"%ls (деталей: %d)" }), m ? Wide(m->name).c_str() : L"?", (int)c.parts.size()); return std::wstring(b); };
    g_pages[garage].build = [carName, forget](Page& p) {
        p.items = { Act({ L"Save this vehicle", L"Bu aracı kaydet", L"Dieses Fahrzeug speichern", L"Guardar este vehículo", L"Сохранить этот транспорт" }, KeepCar) };
        Hold h; for (size_t i = 0; i < g_garage.size(); ++i) p.items.push_back(Named(carName(g_garage[i]), [i] { CallCar(i); }));
        if (!g_garage.empty()) p.items.push_back(To(g_pages[forget].name, forget));
    };
    g_pages[forget].build = [carName](Page& p) {
        p.items.clear(); Hold h;
        for (size_t i = 0; i < g_garage.size(); ++i) p.items.push_back(Named(carName(g_garage[i]), [i] { { Hold h2; if (i < g_garage.size()) g_garage.erase(g_garage.begin() + i); } SaveGarage(); g_refresh = 1; }));
        if (p.items.empty()) p.items.push_back(Note(Tr({ L"The garage is empty", L"Garaj boş", L"Die Garage ist leer", L"El garaje está vacío", L"Гараж пуст" })));
    };
}

static void ExtraSpawn()
{
    int page = AddPage(Tr({ L"Spawn (vehicles, people, objects)", L"Oluştur (araç, insan, nesne)", L"Erzeugen (Fahrzeuge, Menschen, Objekte)", L"Generar (vehículos, gente, objetos)", L"Создать (транспорт, люди, объекты)" }), -1);
    g_searchPage = AddPage(Tr({ L"Search", L"Ara", L"Suche", L"Buscar", L"Поиск" }), page, {}, [](Page& p) {
        p.items = { Note(std::wstring(Tr({ L"Type a name: ", L"Bir ad yaz: ", L"Name eingeben: ", L"Escribe un nombre: ", L"Введите название: " })) + Wide(g_query.c_str()) + L"_") };
        if (g_query.empty()) { p.items.push_back(Note(Tr({ L"The game's own names, in English", L"Oyunun kendi adları (İngilizce)", L"Die Namen des Spiels (englisch)", L"Los nombres del juego, en inglés", L"Названия игры, на английском" }))); return; }
        int found = 0; EachModel([&](const SpawnModel& m, int kind) { if (strstr(m.name, g_query.c_str()) && found++ < 200) p.items.push_back(SpawnItem(&m, kind)); });
        wchar_t b[80]; swprintf(b, 80, Tr({ L"%d found", L"%d sonuç", L"%d gefunden", L"%d encontrados", L"Найдено: %d" }), found); p.items.push_back(Note(b));
    });
    auto keys = [](const std::vector<UINT64>* list, Tx empty) { return [list, empty](Page& p) {
        p.items.clear(); Hold h; for (UINT64 k : *list) { int kind; if (const SpawnModel* m = ModelOf(k, &kind)) p.items.push_back(SpawnItem(m, kind)); }
        if (p.items.empty()) p.items.push_back(Note(Tr(empty))); }; };
    int fav = AddPage(Tr({ L"Favourites", L"Favoriler", L"Favoriten", L"Favoritos", L"Избранное" }), page, {}, keys(&g_favs, { L"Num / on an entry adds it here", L"Bir satırda Num / onu buraya ekler", L"Num / auf einem Eintrag fügt ihn hinzu", L"Num / sobre una entrada la añade aquí", L"Num / на строке добавит её сюда" }));
    int rec = AddPage(Tr({ L"Recently spawned", L"Son oluşturulanlar", L"Zuletzt erzeugt", L"Generados hace poco", L"Недавно созданные" }), page, {}, keys(&g_recent, { L"Nothing yet", L"Henüz yok", L"Noch nichts", L"Nada todavía", L"Пока ничего" }));
    int vehicles = ShelfPage(kVehicles, Tr({ L"Vehicles", L"Araçlar", L"Fahrzeuge", L"Vehículos", L"Транспорт" }), K_VEHICLE, page);
    int people = ShelfPage(kPeds, Tr({ L"People", L"İnsanlar", L"Menschen", L"Gente", L"Люди" }), K_PED, page);
    int objects = AddPage(Tr({ L"Objects", L"Nesneler", L"Objekte", L"Objetos", L"Объекты" }), page); std::vector<Item> shelves;
    for (auto& s : kProps) { int sp = ShelfPage(s, Wide(s.title), K_OBJECT, objects); shelves.push_back(To(Wide(s.title), sp)); }
    g_pages[objects].items = shelves;

    int edit = AddPage(Tr({ L"Object editor", L"Nesne düzenleyici", L"Objekt-Editor", L"Editor de objetos", L"Редактор объектов" }), page);
    int pick = AddPage(Tr({ L"Pick an object", L"Nesne seç", L"Objekt wählen", L"Elegir objeto", L"Выбрать объект" }), edit, {}, [](Page& p) {
        p.items.clear(); Hold h; for (size_t i = 0; i < g_props.size(); ++i) p.items.push_back(Named((g_prop == (int)i ? L"* " : L"") + std::to_wstring(i + 1) + L". " + Wide(g_props[i].name), [i] { g_prop = (int)i; g_refresh = 1; }));
        if (p.items.empty()) p.items.push_back(Note(Tr({ L"Spawn an object first", L"Önce bir nesne oluştur", L"Erzeuge zuerst ein Objekt", L"Genera primero un objeto", L"Сначала создайте объект" }))); });
    int sets = AddPage(Tr({ L"Load a set", L"Takım yükle", L"Satz laden", L"Cargar un conjunto", L"Загрузить набор" }), edit, {}, [](Page& p) {
        p.items.clear(); WIN32_FIND_DATAW fd; HANDLE f = FindFirstFileW((SetsDir() + L"\\*.txt").c_str(), &fd);
        if (f != INVALID_HANDLE_VALUE) { do { std::wstring n = fd.cFileName; p.items.push_back(Named(n.substr(0, n.size() - 4), [n] { LoadPropSet(n); })); } while (FindNextFileW(f, &fd)); FindClose(f); }
        if (p.items.empty()) p.items.push_back(Note(Tr({ L"No saved sets", L"Kayıtlı takım yok", L"Keine gespeicherten Sätze", L"No hay conjuntos guardados", L"Нет сохранённых наборов" }))); });
    Add(edit, {
        To(g_pages[pick].name, pick),
        Nudge({ L"Move east / west", L"Doğu / batı", L"Ost / West", L"Este / oeste", L"Восток / запад" }, [](int d) { MoveProp(0, d); }),
        Nudge({ L"Move north / south", L"Kuzey / güney", L"Nord / Süd", L"Norte / sur", L"Север / юг" }, [](int d) { MoveProp(1, d); }),
        Nudge({ L"Move up / down", L"Yukarı / aşağı", L"Hoch / runter", L"Arriba / abajo", L"Вверх / вниз" }, [](int d) { MoveProp(2, d); }),
        Nudge({ L"Turn", L"Döndür", L"Drehen", L"Girar", L"Повернуть" }, [](int d) { TurnProp(2, d); }),
        Nudge({ L"Pitch", L"Öne / arkaya eğ", L"Neigen", L"Inclinar", L"Наклон" }, [](int d) { TurnProp(0, d); }),
        Nudge({ L"Roll", L"Yana yatır", L"Rollen", L"Ladear", L"Крен" }, [](int d) { TurnProp(1, d); }),
        Cho({ L"Move step", L"Taşıma adımı", L"Bewegungsschritt", L"Paso de movimiento", L"Шаг перемещения" }, &S.moveStep, Nums(kMoveSteps, 4, L"%.2f m")),
        Cho({ L"Turn step", L"Döndürme adımı", L"Drehschritt", L"Paso de giro", L"Шаг поворота" }, &S.turnStep, Nums(kTurnSteps, 4, L"%.0f°")),
        Act({ L"Bring it to me", L"Yanıma getir", L"Zu mir holen", L"Traerlo aquí", L"Переместить ко мне" }, [] { if (LiveProp* p = EditedProp()) Place(p->e, ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(Player(), V3(0, 3, 0))); }),
        Act({ L"Level it (no tilt)", L"Düzle (eğimsiz)", L"Gerade ausrichten", L"Nivelar (sin inclinación)", L"Выровнять" }, [] { if (LiveProp* p = EditedProp()) { Vector3 r = ENTITY::GET_ENTITY_ROTATION(p->e, 2); ENTITY::SET_ENTITY_ROTATION(p->e, V3(0, 0, r.z), 2, TRUE); } }),
        Act({ L"Delete this object", L"Bu nesneyi sil", L"Dieses Objekt löschen", L"Eliminar este objeto", L"Удалить этот объект" }, [] { if (LiveProp* p = EditedProp()) { Remove(p->e); Hold h; g_props.erase(g_props.begin() + g_prop); g_prop = (int)g_props.size() - 1; g_refresh = 1; } }),
        Act({ L"Delete all objects", L"Tüm nesneleri sil", L"Alle Objekte löschen", L"Eliminar todos los objetos", L"Удалить все объекты" }, [] { for (auto& p : g_props) Remove(p.e); Hold h; g_props.clear(); g_prop = -1; g_refresh = 1; }),
        Act({ L"Save all as a set", L"Hepsini takım olarak kaydet", L"Alle als Satz speichern", L"Guardar todo como conjunto", L"Сохранить всё как набор" }, SavePropSet),
        To(g_pages[sets].name, sets),
    });
    Add(page, { To(g_pages[g_searchPage].name, g_searchPage), To(g_pages[fav].name, fav), To(g_pages[rec].name, rec), To(g_pages[edit].name, edit),
        Tog({ L"Sit in spawned vehicles", L"Oluşan araca bin", L"In erzeugte Fahrzeuge setzen", L"Subir a los vehículos generados", L"Садиться в созданный транспорт" }, &t_sitInSpawned),
        To(g_pages[vehicles].name, vehicles), To(g_pages[people].name, people), To(g_pages[objects].name, objects) });

    // the same people as player models
    int model = PageOf(S_PAGE_MODEL), be = AddPage(Tr({ L"All people by name", L"Adıyla tüm insanlar", L"Alle Menschen nach Namen", L"Toda la gente por nombre", L"Все люди по именам" }), model); std::vector<Item> links;
    for (int g = 0; g < kPeds.count; ++g) {
        const SpawnGroup* grp = &kPeds.groups[g];
        links.push_back(To(Wide(grp->title), AddPage(Wide(grp->title), be, {}, [grp](Page& p) { if (p.items.empty()) for (int i = 0; i < grp->count; ++i) { const SpawnModel* m = &grp->models[i]; p.items.push_back(Named(Wide(m->name), [m] { Become(m); })); } })));
    }
    g_pages[be].items = links;
    for (int t : { S_PAGE_MODEL_PEOPLE, S_PAGE_MODEL_ANIMALS }) { int c = PageOf(t); g_pages[c].parent = model; g_pages[model].items.push_back(To(T(t), c)); }
    g_pages[model].items.push_back(To(g_pages[be].name, be));
    g_modelHead = (int)g_pages[model].items.size();                            // PublishPedDefs keeps these
}

static void ExtraWorld()
{
    auto clock = [](int h) { return [h] { CLOCK::SET_CLOCK_TIME((CLOCK::GET_CLOCK_HOURS() + h + 24) % 24, CLOCK::GET_CLOCK_MINUTES(), 0, FALSE); }; };
    int page = PageOf(S_PAGE_WORLD), weather = AddPage(Tr({ L"Weather", L"Hava durumu", L"Wetter", L"Clima", L"Погода" }), page);
    static const Tx names[] = {
        { L"Sunny", L"Güneşli", L"Sonnig", L"Soleado", L"Солнечно" }, { L"Clear", L"Açık", L"Klar", L"Despejado", L"Ясно" }, { L"High pressure", L"Yüksek basınç", L"Hochdruck", L"Alta presión", L"Высокое давление" },
        { L"Mixed", L"Değişken", L"Wechselhaft", L"Variable", L"Переменная" }, { L"Fog", L"Sis", L"Nebel", L"Niebla", L"Туман" }, { L"Heavy fog", L"Yoğun sis", L"Dichter Nebel", L"Niebla densa", L"Густой туман" },
        { L"Heavy rain", L"Şiddetli yağmur", L"Starkregen", L"Lluvia intensa", L"Ливень" }, { L"Thunderstorm", L"Gök gürültülü fırtına", L"Gewitter", L"Tormenta", L"Гроза" }, { L"Lightning", L"Şimşek", L"Blitze", L"Relámpagos", L"Молнии" },
        { L"Tropical storm", L"Tropikal fırtına", L"Tropensturm", L"Tormenta tropical", L"Тропический шторм" }, { L"Hurricane", L"Kasırga", L"Hurrikan", L"Huracán", L"Ураган" } };
    static const Tx grav[] = { { L"Normal", L"Normal", L"Normal", L"Normal", L"Обычная" }, { L"Low", L"Düşük", L"Niedrig", L"Baja", L"Низкая" }, { L"Very low", L"Çok düşük", L"Sehr niedrig", L"Muy baja", L"Очень низкая" }, { L"None", L"Yok", L"Keine", L"Ninguna", L"Нет" } };
    std::vector<std::wstring> w, g; for (auto& n : names) w.push_back(Tr(n)); for (auto& n : grav) g.push_back(Tr(n));
    Add(weather, {
        Cho({ L"Weather", L"Hava", L"Wetter", L"Clima", L"Погода" }, &S.weather, w, [](int) { SetWeather(); }),
        Tog({ L"Keep this weather", L"Bu havayı koru", L"Dieses Wetter behalten", L"Mantener este clima", L"Сохранять погоду" }, &S.holdWeather),
        Act({ L"Back to normal weather", L"Normal havaya dön", L"Zurück zum normalen Wetter", L"Volver al clima normal", L"Вернуть обычную погоду" }, [] { S.holdWeather = false; MISC::CLEAR_WEATHER_TYPE_PERSIST(); }),
        Cho({ L"Rain", L"Yağmur", L"Regen", L"Lluvia", L"Дождь" }, &S.rain, Nums(kRain, 4, L"%.2f"), [](int i) { MISC::SET_RAIN(kRain[i]); }),
        Cho({ L"Wind", L"Rüzgâr", L"Wind", L"Viento", L"Ветер" }, &S.wind, Nums(kWind, 4, L"%.0f m/s"), [](int i) { MISC::SET_WIND_SPEED(kWind[i]); }),
    });
    Add(page, {
        To(g_pages[weather].name, weather),
        Act({ L"One hour later", L"Bir saat ileri", L"Eine Stunde später", L"Una hora más", L"На час вперёд" }, clock(1)), Act({ L"One hour earlier", L"Bir saat geri", L"Eine Stunde früher", L"Una hora menos", L"На час назад" }, clock(-1)),
        Tog({ L"Stop the clock", L"Saati durdur", L"Uhr anhalten", L"Detener el reloj", L"Остановить часы" }, &S.clockFrozen, [](bool on) { CLOCK::PAUSE_CLOCK(on, FALSE); }),
        Tog({ L"Use the PC's clock", L"Bilgisayar saatini kullan", L"PC-Uhr verwenden", L"Usar el reloj del PC", L"Часы как на ПК" }, &S.clockSync),
        Cho({ L"Game speed", L"Oyun hızı", L"Spielgeschwindigkeit", L"Velocidad del juego", L"Скорость игры" }, &S.timeScale, Nums(kScales, 4, L"x%.2f"), [](int i) { if (!i) MISC::SET_TIME_SCALE(1.0f); }),
        Cho({ L"Gravity", L"Yer çekimi", L"Schwerkraft", L"Gravedad", L"Гравитация" }, &S.gravity, g, [](int i) { MISC::SET_GRAVITY_LEVEL(i); }),
        Cho({ L"Traffic", L"Trafik", L"Verkehr", L"Tráfico", L"Движение" }, &S.traffic, Nums(kDensity, 7, L"x%.2f")),
        Cho({ L"People on the streets", L"Sokaktaki insanlar", L"Menschen auf der Straße", L"Gente en la calle", L"Прохожие" }, &S.peds, Nums(kDensity, 7, L"x%.2f")),
        Tog({ L"No police patrols", L"Polis devriyesi yok", L"Keine Polizeistreifen", L"Sin patrullas", L"Без патрулей" }, &S.noCops, [](bool on) { if (!on) PED::SET_CREATE_RANDOM_COPS(TRUE); }),
        Tog({ L"No trains", L"Tren yok", L"Keine Züge", L"Sin trenes", L"Без поездов" }, &S.noTrains, [](bool on) { if (!on) VEHICLE::SET_RANDOM_TRAINS(TRUE); }),
        Tog({ L"No boats", L"Tekne yok", L"Keine Boote", L"Sin barcos", L"Без лодок" }, &S.noBoats, [](bool on) { if (!on) VEHICLE::SET_RANDOM_BOATS(TRUE); }),
        Tog({ L"Everybody flees", L"Herkes kaçsın", L"Alle fliehen", L"Todos huyen", L"Все убегают" }, &S.flee),
        Act({ L"Clear the area (50 m)", L"Çevreyi temizle (50 m)", L"Umgebung räumen (50 m)", L"Despejar la zona (50 m)", L"Очистить область (50 м)" }, [] { MISC::CLEAR_AREA(Coords(Player()), 50.0f, 0); }),
        Act({ L"Explosion ahead", L"Önümde patlama", L"Explosion voraus", L"Explosión delante", L"Взрыв впереди" }, [] { FIRE::ADD_EXPLOSION(ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(Player(), V3(0, 12, 0)), 2, 1.0f, TRUE, FALSE, 1.0f); }),
        Act({ L"Clear screen effects", L"Ekran efektlerini temizle", L"Bildschirmeffekte entfernen", L"Quitar efectos de pantalla", L"Убрать экранные эффекты" }, [] { GRAPHICS::CLEAR_TIMECYCLE_MODIFIER(); CAM::STOP_GAMEPLAY_CAM_SHAKING(TRUE); }),
    });
}

static void ExtraTeleport()
{
    int page = PageOf(S_PAGE_TELEPORT);
    int marks = AddPage(Tr({ L"Mission starts", L"Görev başlangıçları", L"Missionsstarts", L"Inicios de misión", L"Начала миссий" }), page);
    int spots = AddPage(Tr({ L"My places", L"Yerlerim", L"Meine Orte", L"Mis lugares", L"Мои места" }), page);
    int drop = AddPage(Tr({ L"Delete a place", L"Yer sil", L"Ort löschen", L"Eliminar un lugar", L"Удалить место" }), spots);
    for (auto& l : kLandmarks) { std::wstring n = Wide(l.name); g_pages[marks].items.push_back(Named(n, [&l, n] { LandAt(V3(l.x, l.y, l.z), n); })); }
    auto name = [](size_t i) { const Spot& s = g_spots[i]; wchar_t b[96]; swprintf(b, 96, L"%d.  %.0f, %.0f, %.0f", (int)i + 1, s.x, s.y, s.z); return std::wstring(b); };
    g_pages[spots].build = [name, drop](Page& p) {
        p.items = { Act({ L"Save this place", L"Burayı kaydet", L"Diesen Ort speichern", L"Guardar este lugar", L"Сохранить это место" }, [] { Vector3 c = Coords(Mover()); { Hold h; g_spots.push_back({ c.x, c.y, c.z }); } SaveSpots(); g_refresh = 1; }) };
        Hold h; for (size_t i = 0; i < g_spots.size(); ++i) p.items.push_back(Named(name(i), [i] { Spot s; { Hold h2; if (i >= g_spots.size()) return; s = g_spots[i]; } Place(Mover(), V3(s.x, s.y, s.z)); }));
        if (!g_spots.empty()) p.items.push_back(To(g_pages[drop].name, drop));
    };
    g_pages[drop].build = [name](Page& p) {
        p.items.clear(); Hold h; for (size_t i = 0; i < g_spots.size(); ++i) p.items.push_back(Named(name(i), [i] { { Hold h2; if (i < g_spots.size()) g_spots.erase(g_spots.begin() + i); } SaveSpots(); g_refresh = 1; }));
        if (p.items.empty()) p.items.push_back(Note(Tr({ L"No saved places", L"Kayıtlı yer yok", L"Keine gespeicherten Orte", L"No hay lugares guardados", L"Нет сохранённых мест" })));
    };
    auto other = [] { Entity o = PLAYER::VI_GET_SECONDARY_PLAYER_PED(); if (!o.valid()) Say({ L"The other character is not here", L"Diğer karakter ortada yok", L"Die andere Figur ist nicht da", L"El otro personaje no está", L"Второго персонажа нет" }); return o; };
    std::vector<Item> first = {
        Act({ L"To the map waypoint", L"Haritadaki işarete git", L"Zur Kartenmarkierung", L"Al punto del mapa", L"К метке на карте" }, [] {
            if (!HUD::IS_WAYPOINT_ACTIVE()) { Say({ L"No waypoint set on the map", L"Haritada işaret yok", L"Keine Markierung auf der Karte", L"No hay punto en el mapa", L"На карте нет метки" }); return; }
            LandAt(MAP::_GET_WAYPOINT_COORDS(), Tr({ L"the waypoint", L"harita işareti", L"Markierung", L"el punto", L"метка" })); }),
        To(g_pages[spots].name, spots), To(g_pages[marks].name, marks),
        Act({ L"Down 5 m", L"5 m aşağı", L"5 m runter", L"5 m abajo", L"На 5 м вниз" }, [] { Entity e = Mover(); Place(e, ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(e, V3(0, 0, -5))); }),
        Act({ L"To the other character", L"Diğer karakterin yanına git", L"Zur anderen Figur", L"Al otro personaje", L"Ко второму персонажу" }, [other] { Entity o = other(); if (o.valid() && Coords(o).z > -100.0f) Place(Mover(), ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(o, V3(0, -2.5f, 0))); }),
        Act({ L"Bring the other character", L"Diğer karakteri getir", L"Andere Figur herholen", L"Traer al otro personaje", L"Позвать второго персонажа" }, [other] { Entity o = other(); if (o.valid()) Place(o, ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(Player(), V3(0, 2.5f, 0))); }),
    };
    auto& it = g_pages[page].items; it.insert(it.begin(), first.begin(), first.end());
}

static void ExtraStory()
{
    int page = AddPage(Tr({ L"Story missions", L"Hikâye görevleri", L"Story-Missionen", L"Misiones de la historia", L"Сюжетные миссии" }), -1);
    int offers = AddPage(Tr({ L"Pass a mission on offer", L"Açık bir görevi geç", L"Verfügbare Mission bestehen", L"Superar una misión disponible", L"Пройти доступную миссию" }), page, {}, [](Page& p) {
        p.items.clear(); Hold h; static DWORD asked;
        if (GetTickCount() - asked > 1500) { asked = GetTickCount(); g_jobs.push_back(ReadOffers); }
        for (auto* m : g_offers) { wchar_t b[160]; swprintf(b, 160, L"%d: %ls", m->chapter, Wide(m->title).c_str()); p.items.push_back(Named(b, [m] { char l[40]; sprintf(l, "pass 0x%08X", m->node); SayFlow(Flow(l)); ReadOffers(); })); }
        if (p.items.empty()) p.items.push_back(Note(g_offersState == 0 ? L"..." : g_offersState > 0 ? Tr({ L"No mission is on offer now", L"Şu an açık görev yok", L"Zurzeit keine Mission verfügbar", L"No hay misiones disponibles", L"Сейчас нет доступных миссий" }) : Tr({ L"The story cannot be read now", L"Hikâye şu an okunamıyor", L"Die Story ist gerade nicht lesbar", L"No se puede leer la historia ahora", L"Сюжет сейчас не читается" }))); });
    int arm = AddPage(Tr({ L"Hold a mission that starts by itself", L"Kendiliğinden başlayan görevi hazırla", L"Selbststartende Mission vormerken", L"Preparar una misión automática", L"Подготовить самозапускающуюся миссию" }), page);
    for (auto& m : kStory) if (m.selfStart && *m.title) { const StoryMission* sm = &m; wchar_t b[160]; swprintf(b, 160, L"%d: %ls", m.chapter, Wide(m.title).c_str()); g_pages[arm].items.push_back(Named(b, [sm] { char l[40]; sprintf(l, "arm 0x%08X", sm->node); SayFlow(Flow(l)); })); }
    Add(page, {
        Note(Tr({ L"Save first: this cannot be undone", L"Önce kaydet: geri alınamaz", L"Vorher speichern: nicht umkehrbar", L"Guarda antes: no se puede deshacer", L"Сначала сохранитесь: не отменить" })),
        To(g_pages[offers].name, offers), To(g_pages[arm].name, arm),
        Act({ L"Story status", L"Hikâye durumu", L"Story-Status", L"Estado de la historia", L"Состояние сюжета" }, [] { SayFlow(Flow("")); }),
        Act({ L"Show held missions", L"Hazırlananları göster", L"Vorgemerkte anzeigen", L"Mostrar preparadas", L"Показать подготовленные" }, [] { SayFlow(Flow("arm")); }),
        Act({ L"Clear held missions", L"Hazırlananları temizle", L"Vorgemerkte löschen", L"Borrar preparadas", L"Сбросить подготовленные" }, [] { SayFlow(Flow("arm clear")); }),
    });
}

static void ExtraKeys()
{
    AddPage(Tr({ L"Keys and hotkeys", L"Tuşlar ve kısayollar", L"Tasten und Kurztasten", L"Teclas y atajos", L"Клавиши и горячие клавиши" }), -1, {}, [](Page& p) {
        p.items = { Named(std::wstring(Tr({ L"Menu key: ", L"Menü tuşu: ", L"Menütaste: ", L"Tecla del menú: ", L"Клавиша меню: " })) + KeyName(g_menuKey), nullptr),
            Tog({ L"Open with the pad (RB + right)", L"Gamepad ile aç (RB + sağ)", L"Mit Gamepad öffnen (RB + rechts)", L"Abrir con el mando (RB + derecha)", L"Открывать геймпадом (RB + вправо)" }, &g_pad),
            Note(Tr({ L"Num + on a row sets its hotkey", L"Bir satırda Num +: kısayol ata", L"Num + auf einer Zeile: Kurztaste", L"Num + en una fila: atajo", L"Num + на строке: горячая клавиша" })) };
        p.items[0].capture = 1;
        for (auto& h : g_hotkeys) p.items.push_back(Note(KeyName(h.first) + L"  ›  " + h.second)); });
}
static void BuildExtraPages()
{
    LoadFiles(); LoadKeys();
    ExtraPlayer(); ExtraTeleport(); ExtraWorld(); ExtraVehicle(); ExtraSpawn(); ExtraStory(); ExtraLua(); ExtraKeys();
    // places: the long fixed list belongs under Teleport
    int places = PageOf(S_PAGE_PLACES), tp = PageOf(S_PAGE_TELEPORT); g_pages[places].parent = tp; g_pages[tp].items.insert(g_pages[tp].items.begin() + 1, To(T(S_PAGE_PLACES), places));
}
