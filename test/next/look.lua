-- Starts a game and saves pictures. The key of the control, opt.key (1 keyboard, 4 mouse), is
-- pressed again and again until the game has begun.
--   opt.stage=0..5   the stage            opt.shots="40,90"  passes at which a picture is saved
--   opt.front=1      no key: a picture of the front each second
--   opt.hz=60        60 pictures a second
--   opt.fire=1       hold fire            opt.safe=1  no damage          opt.end=N  the last man goes at pass N
local G = { stage = 3, hostages = 4, continued = 5, left = 6, grenades = 10, magazines = 11, power = 12, damage = 13 }
local shots, shot = {}, 1
for n in (opt.shots or "40"):gmatch("%d+") do shots[#shots + 1] = tonumber(n) end
local t0, last, begun, front, f = machine.time:as_double(), 0, false, 0, 0
local base, lates, long, prev = nil, 0, 0, nil
local control = opt.key or "1"
frame_hook = emu.add_machine_frame_notifier(function()
  local now = machine.time:as_double()
  f = f + 1
  if opt.front then
    if now > (tonumber(opt.from or 10)) and now >= front + tonumber(opt.step or 1) then front = now; machine.video:snapshot(); say("%.1f pc %04x sp %04x", now, cpu.state["PC"].value, cpu.state["SP"].value) end
    for t, k in (opt.keys or ""):gmatch("([%d.]+):(%w+)") do t = tonumber(t); if now >= t and now < t + 0.15 then key(k, true) elseif now >= t + 0.15 and now < t + 0.3 then key(k, false) end end
    return
  end
  if now < 13 then return end
  if peekw("passes") == 0 then hurry() end
  if not chosen() and not begun then key(control, f % 24 < 6) return end
  if not begun then begun = true; key(control, false); say("%.1f a game begins", now) end
  if opt.stage and peekw("passes") == 0 then poke("game", G.stage, tonumber(opt.stage)) end
  local p = peekw("passes")
  if p == 0 then return end
  base = base or p
  if opt.safe then poke("game", G.damage, 0) end
  if opt.fire then key("5", true) end
  if opt["end"] and p == tonumber(opt["end"]) then for i = 1, 3 do poke("game", G.left + i, 0) end end
  if shots[shot] and p >= shots[shot] then
    shot = shot + 1
    machine.video:snapshot()
    say("%.2f pass %d pictures %d late %d short %d men %02x damage %02x score %02x%02x%02x camera %d", now, p, peekw("pictures"), peekw("late_pictures"), peekw("slots_short"),
      peek("game", G.left + 1), peek("game", G.damage), peek("game", 0), peek("game", 1), peek("game", 2), peekw("camera"))
  end
end)
-- opt.hz=60 changes the video before the program starts.
if opt.hz == "60" then
  local set = false
  hz_hook = emu.add_machine_frame_notifier(function()
    if not set and machine.time:as_double() > 8 then
      set = true
      local was = iosp:read_u8(0x243B)
      iosp:write_u8(0x243B, 5)
      iosp:write_u8(0x253B, iosp:read_u8(0x253B) | 4)
      iosp:write_u8(0x243B, was)
    end
  end)
end
