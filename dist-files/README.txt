ScriptHookVI - script hook for GTA VI (Xbox title build 930.048.020) running under the darner, larp or VIctory Bogdy runtime.
Unofficial. Contains no game code or assets. Not affiliated with Rockstar Games or Take-Two Interactive.

INSTALL
  Extract everything in this zip into the game folder (the folder that holds the game's .exe; with darner,
  darner.exe is there too), so that you get:
    <game>\xinput1_4.dll                  loader for darner
    <game>\ScriptHookVI.dll
    <game>\mods\ScriptHookVI\ScriptHookVI.ini
    <game>\mods\NativeTrainerVI\NativeTrainerVI.asi
    <game>\mods\NativeTrainerVI\scripts\hello\main.lua   an example Lua mod
    <game>\winmm\winmm.dll                loader for larp and VIctory Bogdy
  larp: move winmm\winmm.dll next to larp.exe (larp's bin folder).
  VIctory Bogdy: copy winmm\winmm.dll next to victory-amd.exe, in
    %LOCALAPPDATA%\VIctoryBogdy\launcher\versions\<version>\   (for example v2.4.0)
    and copy it again into the new version folder after every launcher update.
    ScriptHookVI.dll and the mods folder stay in the game folder. It also works beside VIctory's ViceHook.
  With darner, skip this.
  Start the game. In game, press F4 for the trainer menu, F11 for the native console.

MODS
  Every mod goes in its own folder: <game>\mods\<ModName>\<ModName>.asi
  Loose .asi files (in the game folder or directly in mods\) are NOT loaded, on purpose.
  Rename a mod's folder to start with _ to switch it off.
  Lua mods for the trainer: mods\NativeTrainerVI\scripts\<name>\main.lua (see docs/LUA-API.md on GitHub).

LANGUAGE
  mods\ScriptHookVI\ScriptHookVI.ini -> language=auto | en | tr | de | es | ru

UNINSTALL
  Delete xinput1_4.dll (darner) or the winmm.dll next to larp.exe / victory-amd.exe (and, if you like, ScriptHookVI.dll and the mods folder).

LOG / PROBLEMS
  mods\ScriptHookVI\ScriptHookVI.log
  Full documentation: https://github.com/nanoeray/ScriptHookVI

THIRD-PARTY
  Includes code from ViceHook (MIT), MinHook (BSD-2), Lua 5.4.7 (MIT) and the GTA VI native database
  (CC BY 4.0). See licenses\THIRD-PARTY-NOTICES.md.
