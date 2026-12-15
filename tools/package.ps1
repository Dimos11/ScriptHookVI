# Packs the build output (out\) into the two release zips in dist\:
#   ScriptHookVI-<ver>.zip      laid out like the game folder (extract into the folder that holds the game's exe);
#                               winmm\winmm.dll in it is the loader for larp and VIctory Bogdy and goes next to their exe
#   ScriptHookVI-SDK-<ver>.zip  sdk\ (main.h, natives.h, nativecaller.h, ScriptHookVI.lib), the example mods and the guides
param([Parameter(Mandatory = $true)][string]$Version)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$out = Join-Path $root 'out'
$dist = Join-Path $root 'dist'
$stage = Join-Path $dist 'stage'
if (Test-Path $dist) { Remove-Item -Recurse -Force $dist }

# --- runtime package
$game = Join-Path $stage 'game'
New-Item -ItemType Directory -Force "$game\mods\ScriptHookVI", "$game\mods\NativeTrainerVI\scripts\hello", "$game\winmm", "$game\licenses" | Out-Null
Copy-Item "$out\xinput1_4.dll", "$out\ScriptHookVI.dll" $game
Copy-Item "$out\winmm\winmm.dll" "$game\winmm\"
Copy-Item "$root\dist-files\ScriptHookVI.ini" "$game\mods\ScriptHookVI\ScriptHookVI.ini"
Copy-Item "$out\NativeTrainerVI.asi" "$game\mods\NativeTrainerVI\"
Copy-Item "$root\examples\lua\hello\main.lua" "$game\mods\NativeTrainerVI\scripts\hello\"
function Copy-Licenses($to) {
    Copy-Item "$root\THIRD-PARTY-NOTICES.md" $to
    Copy-Item "$root\third_party\vicehook\LICENSE" "$to\LICENSE-ViceHook.txt"
    Copy-Item "$root\third_party\vicehook\LICENSE-nativedb" "$to\LICENSE-nativedb-CC-BY-4.0.txt"
    Copy-Item "$root\third_party\minhook\LICENSE.txt" "$to\LICENSE-MinHook.txt"
    Copy-Item "$root\third_party\lua\LICENSE.txt" "$to\LICENSE-Lua.txt"
}
Copy-Licenses "$game\licenses"
Copy-Item "$root\LICENSE" "$game\LICENSE-ScriptHookVI.txt"
Copy-Item "$root\dist-files\README.txt" "$game\ScriptHookVI-README.txt"
Compress-Archive -Path "$game\*" -DestinationPath "$dist\ScriptHookVI-$Version.zip"

# --- SDK package
$sdk = Join-Path $stage 'sdk'
New-Item -ItemType Directory -Force "$sdk\sdk", "$sdk\examples\HelloVI", "$sdk\examples\lua\hello", "$sdk\docs", "$sdk\licenses" | Out-Null
Copy-Item "$root\sdk\main.h", "$root\sdk\natives.h", "$root\sdk\nativecaller.h", "$out\ScriptHookVI.lib" "$sdk\sdk\"
Copy-Item "$root\examples\HelloVI\HelloVI.cpp" "$sdk\examples\HelloVI\"
Copy-Item "$out\HelloVI.asi" "$sdk\examples\HelloVI\"
Copy-Item "$root\examples\lua\hello\main.lua" "$sdk\examples\lua\hello\"
Copy-Item "$root\docs\DEVELOPING.md", "$root\docs\LUA-API.md" "$sdk\docs\"
Copy-Licenses "$sdk\licenses"
Copy-Item "$root\LICENSE" "$sdk\"
Compress-Archive -Path "$sdk\*" -DestinationPath "$dist\ScriptHookVI-SDK-$Version.zip"

Remove-Item -Recurse -Force $stage
Get-ChildItem $dist | ForEach-Object { "{0}  {1:N0} bytes" -f $_.Name, $_.Length }
