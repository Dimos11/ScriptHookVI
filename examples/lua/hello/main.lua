-- A small Lua mod for NativeTrainerVI: copy this folder to mods\NativeTrainerVI\scripts\hello\.
-- The functions are in docs/LUA-API.md.
local page = vh.page("Hello")

page:action("Where am I?", function()
    local me = vh.native("PLAYER::PLAYER_PED_ID")
    local at = vh.native("ENTITY::GET_ENTITY_COORDS", me, true)
    vh.notify(string.format("x %.1f  y %.1f  z %.1f", at.x, at.y, at.z))
end)

local keep, last = false, 0
page:toggle("Keep health full", false, function(on) keep = on end)
vh.on_frame(function()
    if not keep or vh.ticks() - last < 500 then return end  -- twice a second is enough
    last = vh.ticks()
    local me = vh.native("PLAYER::PLAYER_PED_ID")
    vh.native("ENTITY::SET_ENTITY_HEALTH", me, vh.native("ENTITY::GET_ENTITY_MAX_HEALTH", me, true), nil, false, false)
end)

page:action("Heal", function()
    local me = vh.native("PLAYER::PLAYER_PED_ID")
    vh.native("ENTITY::SET_ENTITY_HEALTH", me, vh.native("ENTITY::GET_ENTITY_MAX_HEALTH", me, true), nil, false, false)
end)
