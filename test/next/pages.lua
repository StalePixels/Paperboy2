-- The pages that a normal ride does not show: the girl, new keys, the start
-- banner, pause, the cheat text, the bonus, a day with nothing delivered, and
-- the end by BREAK. It writes the state that leads to each.
local p = ...
local step, at, wait = 1, 0, 0
local function tap(row, bit) return { row, bit } end
-- frames to wait, keys to press for 8 frames, a name for the snapshot before them
local plan = {
    { 200, { tap(7, 2) } }, { 60, { tap(3, 0) }, "girl" }, { 60, { tap(3, 3) } },
    { 40, { tap(1, 0) }, "keys" }, { 20, { tap(1, 1) } }, { 20, { tap(1, 2) } }, { 20, { tap(1, 3) } }, { 20, { tap(7, 3) } },
    { 20, { tap(6, 4) } }, { 20, { tap(7, 2) }, "keys2" }, { 60, { tap(3, 2) } }, { 80, { tap(7, 2) } }, { 80, { tap(7, 2) }, "map" },
    { 60, { tap(0, 0), tap(3, 0), tap(4, 0), tap(1, 4) } }, { 30, {}, "cheat" },
    { 120, {}, nil, function() p.set8("py", 2) end },
    { 80, { tap(7, 2) } }, { 120, {}, nil, function() p.set8("py", 2) end },
    { 60, {}, "start" }, { 30, {}, nil, function() p.set8("damage_add", 60) p.set8("score_add", 40) p.set8("py", 8) end },
    { 12, {}, "finish" }, { 60, {}, "bonus" }, { 150, {}, "fired" }, { 170, { tap(7, 2) }, "paper" },
    { 80, { tap(3, 2) } }, { 80, { tap(7, 2) } }, { 80, { tap(7, 2) } }, { 100, { tap(7, 0), tap(0, 0) } }, { 30, {}, "abort" }, { 200, {}, "menu" },
}
return function(frame)
    if frame < 850 then at = frame return end
    local s = plan[step]
    if not s then return end
    local d = frame - at
    if d == s[1] then
        if s[3] then p.snap(s[3]) end
        for _, k in ipairs(s[2]) do p.key(k[1], k[2], true) end
        if s[4] then s[4]() end
    elseif d == s[1] + 8 then
        for _, k in ipairs(s[2]) do p.key(k[1], k[2], false) end
        p.log("%d step %d leg %d course %d py %d score %d damage %d girl %d cheat %d", frame, step, p.u8("leg"), p.u8("course"), p.u8("py"), p.u16("score"), p.u16("damage"), p.u8("girl"), p.u8("cheat"))
        step = step + 1 at = frame
    end
end
