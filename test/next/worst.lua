-- The busiest picture: every place of the table has a thing, with pictures of the largest kinds of
-- the stage, held still by writing the state in each frame. opt.stage=0..5, opt.passes=N.
local frame, picked, t0, p0, l0 = 0, nil, nil, nil, nil
local N = tonumber(opt.passes or 200)
frame_hook = emu.add_machine_frame_notifier(function()
  local now = machine.time:as_double()
  frame = frame + 1
  if now < 13 then return end
  if peekw("passes") == 0 then hurry() end
  if not chosen() and not picked then key("1", frame % 24 < 6) return end
  if not picked then
    picked = true
    key("1", false)
  end
  local p = peekw("passes")
  if p == 0 then if opt.stage then poke("game", 3, tonumber(opt.stage)) end return end
  poke("game", 13, 0)
  -- soldiers in four poses, cars, close men and explosions, spread over the area
  local kinds = { 30, 31, 32, 33, 75, 76, 77, 0, 28, 5, 38, 40, 34, 35, 36, 37 }
  for i = 0, 15 do
    local at = i * 16
    poke("objs", at, kinds[i + 1])
    poke("objs", at + 1, 28 + (i % 6) * 14 + (p + i) % 8)
    poke("objs", at + 2, 40 + (i * 37) % 100)
    poke("objs", at + 5, 100)
    poke("objs", at + 11, 1 + i % 6)
    poke("objs", at + 12, 50)
    poke("objs", at + 14, 0)
  end
  if not t0 and p > 60 then t0 = now; p0 = peekw("pictures"); l0 = peekw("late_pictures") end
  if t0 and p == 120 and not shot then shot = true; machine.video:snapshot() end
  if t0 and p >= 60 + N and not done then
    done = true
    say("%.1f pictures a second, %d late of %d, %d tiles without a place", (peekw("pictures") - p0) / (now - t0), peekw("late_pictures") - l0, peekw("pictures") - p0, peekw("slots_short"))
  end
end)
