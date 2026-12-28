-- The first minutes: title, boy, menu, newspaper, street map, and riding.
local p = ...
local last = -1
local step, at = 1, 0
-- wait: frames after the step before. key: row, bit, held for 6 frames.
local keys = { { 700, 7, 0 }, { 60, 3, 1 }, { 60, 3, 2 }, { 100, 7, 0 }, { 60, 7, 0 } }
return function(frame)
    if frame < 400 then return end
    if at == 0 then
        local v = p.u16("clock")
        if v == last or v == 0 then last = v return end
        at = frame
        p.log("clock runs at frame %d", frame)
    end
    local k = keys[step]
    if k then
        if step == 1 then k[1] = 150 end
        local d = frame - at
        if d == k[1] - 2 then p.snap("step " .. step) end
        if d == k[1] then p.key(k[2], k[3], true) end
        if d == k[1] + 6 then p.key(k[2], k[3], false) step = step + 1 at = frame end
        return
    end
    if (frame - at) % 50 == 0 then
        p.log("%d px %d py %d steer %d leg %d lives %d shown %d score %d", frame, p.u8("px"), p.u8("py"), p.u8("steer"), p.u8("leg"), p.u8("lives"), p.u8("shown_n"), p.u16("score"))
    end
    if (frame - at) % 150 == 100 then p.snap("ride") end
end
