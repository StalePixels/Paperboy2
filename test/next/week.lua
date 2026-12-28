-- Plays days with the cheat on. The mailboxes of a street are filled shortly
-- before its end, all but one on odd days. WEEK_DAY in the environment is the
-- first day, 0 to 5.
local p = ...
local first = tonumber(os.getenv("WEEK_DAY") or "0")
local was, started, filled = "", false, ""
return function(frame)
    if frame < 840 then return end
    local t = frame % 40
    p.key(3, frame < 1000 and 1 or 2, t < 6 and frame < 1160)
    p.key(7, 2, t < 6)
    p.key(2, 0, t > 8 and t < 30)
    if frame < 1160 then return end
    p.set8("cheat", 1)
    if not started then
        started = true
        p.set8("day", first)
        p.log("starts at day %d", first)
    end
    local leg, day, course, py = p.u8("leg"), p.u8("day"), p.u8("course"), p.u8("py")
    local now = string.format("street %d day %d leg %d course %d", p.u8("street"), day, leg, course)
    if now ~= was then
        p.log("%d %s: score %d damage %d delivered %d lost %d lives %d seed %d", frame, now, p.u16("score"), p.u16("damage"),
            p.u8("delivered"), p.u8("lost"), p.u8("lives"), p.u16("week_seed"))
        was = now
    end
    if course == 0 and py < 20 and py > 0 and filled ~= now then
        filled = now
        local n = leg == 1 and 1 or 0
        local count = p.u8("boxes_n", n)
        for i = 0, count - 1 do
            local b = p.at("boxes") + n * 36 + i * 3
            local place = p.mem:read_u16(b)
            if p.mem:read_u8(b + 2) == 0 and not (day % 2 == 1 and i == 0) then
                p.mem:write_u8(p.at("map") + place - 0xA800, 0xFF)
            end
        end
    end
    if frame % 200 == 0 then p.snap(now .. " py " .. py) end
end
