-- The busiest scene that the rules allow: 16 things and 4 papers near the
-- rider, held there. Counts the pictures that miss their frame.
local p = ...
local at, sent, missed, seen, worst = 0, 0, 0, 0, 0
local io = p.cpu.spaces["io"]
tap = io:install_write_tap(0x303B, 0x303B, "sprites", function() sent = sent + 1 end)
return function(frame)
    if frame < 840 then return end
    -- through the title, the menu, the newspaper and the map of the houses
    local t = (frame - 840) % 60
    if at == 0 then
        p.key(3, frame < 1000 and 1 or 2, t < 6 and frame < 1160)
        p.key(7, 2, t < 6)
        if p.u8("py") == 230 then at = frame p.key(7, 2, false) end
        return
    end
    p.set8("blink", 13)
    p.set8("cheat", 1)
    local px, py = p.u8("px"), p.u8("py")
    for i = 0, 15 do
        local sprites = { 0x22, 0x23, 0x2F, 0x28, 0x2C, 0x0D, 0x10, 0x31, 0x25, 0x26, 0x20, 0x17, 0x1A, 0x19, 0x30, 0x2A }
        local b = p.at("things") + i * 12
        p.mem:write_u8(b, 2)
        p.mem:write_u8(b + 1, (px - 6 + (i % 5) * 4) & 63)
        p.mem:write_u8(b + 2, py - 10 + (i // 5) * 3)
        p.mem:write_u8(b + 3, 0)
        p.mem:write_u8(b + 4, 0)
        p.mem:write_u8(b + 5, sprites[(i + frame // 40) % 16 + 1])
        p.mem:write_u8(b + 6, 0xFF)
        p.mem:write_u8(b + 7, 0)
        p.mem:write_u8(b + 8, 0)
    end
    p.key(7, 0, frame % 10 < 5)
    p.key(2, 0, true)
    if frame > at + 20 and frame <= at + 420 then
        seen = seen + 1
        if sent == 0 then missed = missed + 1 end
        worst = math.max(worst, p.u8("shown_n"))
    end
    sent = 0
    if frame == at + 200 then p.snap("busy") end
    if frame == at + 421 then p.log("frames %d, without a new picture %d, most things %d, py %d", seen, missed, worst, p.u8("py")) end
end
