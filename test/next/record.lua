-- Rides with keys at random, and writes the state after each pass to
-- passes.log, for test/next/replay.py. REC_SEED is the seed of the keys.
local p = ...
local out = assert(io.open(os.getenv("PB_OUT") .. "/passes.log", "w"))
math.randomseed(tonumber(os.getenv("REC_SEED") or "1"))
local keys = { { 5, 1 }, { 5, 0 }, { 2, 0 }, { 1, 0 }, { 7, 0 } }     -- O P Q A SPACE
local names = { "px", "py", "steer", "leg", "course", "papers", "jump", "blink", "counter", "last_random", "lives", "day",
    "headline", "delivered", "lost", "score_add", "damage_add", "cheat" }
local function state()
    local t = {}
    for _, k in ipairs(names) do t[#t + 1] = p.u8(k) end
    t[#t + 1] = p.u16("seed") t[#t + 1] = p.u16("week_seed")
    local things = {}
    local b = p.at("things")
    for i = 0, 239 do things[#things + 1] = string.format("%02x", p.mem:read_u8(b + i)) end
    local sum, m = 0, p.at("map")
    for i = 0, 4095 do sum = (sum * 31 + p.mem:read_u8(m + i)) & 0xFFFFFFFF end
    return table.concat(t, " ") .. " " .. sum .. " " .. table.concat(things)
end
-- read_keys starts with in_keys = 0, once before each pass. At that moment the
-- state is that of the pass before, and in_keys still has the keys of it.
tap4 = p.mem:install_write_tap(p.at("in_keys"), p.at("in_keys"), "keys", function(_, data)
    if data == 0 then out:write(p.u8("in_keys"), " ", state(), "\n") end
end)
return function(frame)
    if frame < 840 then return end
    local t = frame % 60
    if frame < 1160 then p.key(3, frame < 1000 and 1 or 2, t < 6) p.key(7, 2, t < 6) return end
    if frame == 1160 then p.set8("cheat", 1) end
    if frame % 11 == 0 then
        for i, k in ipairs(keys) do p.key(k[1], k[2], math.random() < ({ .12, .12, .5, .1, .3 })[i]) end
    end
    if frame % 97 < 8 then for _, k in ipairs(keys) do p.key(k[1], k[2], false) end end
end
