local machine = manager.machine
local cpu = machine.devices[":maincpu"]
local mem = cpu.spaces["program"]
local function say(...) print("probe: " .. string.format(...)) end
-- A variable in main memory, by its name in C.
local function peek(name, at) return mem:read_u8((sym[name] & 0xFFFF) + (at or 0)) end
local function peekw(name, at) return peek(name, at) | peek(name, (at or 0) + 1) << 8 end
local function poke(name, at, v) mem:write_u8((sym[name] & 0xFFFF) + at, v) end
local keymap = {}
for tag, port in pairs(machine.ioport.ports) do
  for n, field in pairs(port.fields) do keymap[tag .. "|" .. n] = field end
end
local down = {}
local function find(c)
  for n, field in pairs(keymap) do
    local t = n:match("|(.*)$")
    if t == c or t:match("^" .. c:gsub("%p", "%%%0") .. "%s") then return field end
  end
end
local function key(c, on)
  local f = find(c)
  if not f then say("no key %s", c) return end
  if on then f:set_value(1) else f:clear_value() end
end
local iosp = cpu.spaces["io"]
local function nextreg(n)
  local was = iosp:read_u8(0x243B)
  iosp:write_u8(0x243B, n)
  local v = iosp:read_u8(0x253B)
  iosp:write_u8(0x243B, was)
  return v
end
-- The waits before a stage go by at once: time runs ahead, and a tune is over. Until the first pass.
local function hurry()
  local t = peekw("ticks") + 60
  poke("ticks", 0, t & 255)
  poke("ticks", 1, t >> 8 & 255)
  poke("tune_on", 0, 0)
end
-- A control is chosen, so the menu is over.
local function chosen() return peek("keys_of") ~= 0 or peek("mouse_on") == 1 end
