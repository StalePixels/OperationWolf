-- Lets a stage run to pass opt.at, then holds everything still, saves the picture and writes the
-- state to state.txt. state.py puts the same picture together on this computer.
local frame, begun, held, saved = 0, false, nil, false
local AT = tonumber(opt.at or 150)
frame_hook = emu.add_machine_frame_notifier(function()
  frame = frame + 1
  if machine.time:as_double() < 13 or saved then return end
  if peekw("passes") == 0 then hurry() end
  if not chosen() and not begun then key("1", frame % 24 < 6) return end
  if not begun then begun = true; key("1", false) end
  local p = peekw("passes")
  if p == 0 then if opt.stage then poke("game", 3, tonumber(opt.stage)) end return end
  poke("game", 13, 0)
  if p < AT then return end
  for i = 0, 15 do
    poke("objs", i * 16 + 3, 0); poke("objs", i * 16 + 4, 0); poke("objs", i * 16 + 5, 100); poke("objs", i * 16 + 10, 0)
  end
  poke("game", 28, 3)       -- the phase
  poke("game", 30, 0)       -- and nobody new comes
  if p >= AT + 8 then
    saved = true
    machine.video:snapshot()
    local f = io.open(out .. "state.txt", "w")
    local function row(name, n) local t = {} for i = 0, n - 1 do t[#t + 1] = string.format("%02x", peek(name, i)) end f:write(name, " ", table.concat(t), "\n") end
    row("objs", 256); row("game", 48); row("camera", 2); row("mouse_on", 1)
    f:close()
    say("held at pass %d, camera %d", p, peekw("camera"))
  end
end)
