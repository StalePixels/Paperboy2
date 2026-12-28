-- Plays the program by its own variables. PB_MAP is the link map of the build,
-- PB_OUT the folder for snapshots and the log, PB_PLAN a Lua file that returns
-- a function (frame, p), called for each frame of the machine.
local pinesy = ...
local env = os.getenv
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem = cpu.spaces["program"]
local out = assert(io.open(env("PB_OUT") .. "/play.log", "w"))
local symbol = {}
for line in io.lines(env("PB_MAP")) do
    local name, value = line:match("^(%S+)%s+= %$(%x+)")
    if name then symbol[name] = tonumber(value, 16) end
end
p = { symbol = symbol, m = m, mem = mem, cpu = cpu }
-- Bytes of any page, whatever is mapped.
function p.ram(page, offset, n) return pinesy.ram_read(0x40000 + page * 0x2000 + offset, n) end
-- Variables of the program are in main memory, which is always mapped.
function p.at(name) return assert(symbol["_" .. name], name .. " is not in the map") end
function p.u8(name, i) return mem:read_u8(p.at(name) + (i or 0)) end
function p.u16(name, i) return mem:read_u16(p.at(name) + (i or 0)) end
function p.set8(name, v, i) mem:write_u8(p.at(name) + (i or 0), v) end
function p.log(...) out:write(string.format(...), "\n") out:flush() end
-- Row 0 to 7 is the line of the keyboard from CAPS to SPACE, bit 0 is the outer key.
function p.key(row, bit, on)
    for _, f in pairs(m.ioport.ports[":LINE" .. row].fields) do
        if f.mask == (1 << bit) then if on then f:set_value(1) else f:clear_value() end end
    end
end
function p.snap(name) m.video:snapshot() p.log("snap %s at %d", name, frame) end
frame = 0
local plan = assert(loadfile(env("PB_PLAN")))(p)
note = emu.add_machine_frame_notifier(function()
    frame = frame + 1
    local ok, e = pcall(plan, frame, p)
    if not ok then p.log("ERROR %s", e) note = nil end
end)
