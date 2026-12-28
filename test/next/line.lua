-- The time of a frame that the display does not need, in the busiest scene. It
-- takes the time from the interrupt to the moment when frame_wait starts.
local p = ...
local busy = assert(loadfile((os.getenv("PB_PLAN"):gsub("line%.lua$", "busy.lua"))))(p)
local start, worst, n = 0, 0, 0
local last
tap2 = p.mem:install_read_tap(p.at("frame_wait"), p.at("frame_wait"), "ready", function()
    local t = p.m.time:as_double()
    if last ~= start then
        last = start
        n = n + 1
        if n > 200 then worst = math.max(worst, t - start) end
    end
end)
tap3 = p.mem:install_read_tap(p.at("sp_irq_isr"), p.at("sp_irq_isr"), "irq", function() start = p.m.time:as_double() end)
return function(frame)
    busy(frame)
    if frame % 200 == 0 and n > 200 then p.log("frame %d: ready %.1f ms after the interrupt at worst", frame, worst * 1000) end
end
