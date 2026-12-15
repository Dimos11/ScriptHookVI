# Third-party notices

ScriptHookVI and NativeTrainerVI include code and data from these projects. Each keeps its own licence; the
full texts are in `third_party/` (and in `licenses\` inside the release zips).

| What | Where it is used | Licence | Source |
| --- | --- | --- | --- |
| **ViceHook** 0.10.0, © 2026 Ethan Aldrich | Drawing, console, input, spawning, vehicle parts, story flow and engine patterns (`third_party/vicehook/src`, changed for ScriptHookVI: each file says how); the trainer's Lua host and spawn, weapon, place and story lists (`trainer/lua`, `trainer/data`); `docs/LUA-API.md` | MIT (`third_party/vicehook/LICENSE`) | https://github.com/0x000NULL/vicehook |
| **GTA VI native database** (names and signatures in `sdk/natives.h` and the Lua native table) | SDK, console, Lua mods | CC BY 4.0 (`third_party/vicehook/LICENSE-nativedb`) | GTA VI NativeDB from the ScriptHook VI project (modpapi/scripthook-vi), as shipped with ViceHook |
| **MinHook** 1.3.3, © Tsuda Kageyu | Function hooks for input and drawing | BSD 2-Clause (`third_party/minhook/LICENSE.txt`) | https://github.com/TsudaKageyu/minhook |
| **Lua** 5.4.7, © 1994-2024 Lua.org, PUC-Rio | Lua mods in the trainer | MIT (`third_party/lua/LICENSE.txt`) | https://www.lua.org |

Nothing in this repository comes from the game. ViceMenu's picture pack is not included; the trainer only
shows pictures if you put such a pack in its `previews` folder yourself.
