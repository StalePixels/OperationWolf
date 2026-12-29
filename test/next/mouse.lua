-- Starts a game with the mouse, moves it, shoots and throws a grenade.
local frame, begun, step, t0, b, g = 0, false, 0, nil, nil, nil
local function check(ok, what) say("%s: %s", what, ok and "ok" or "WRONG") end
frame_hook = emu.add_machine_frame_notifier(function()
  frame = frame + 1
  local now = machine.time:as_double()
  if now < 13 then return end
  if peekw("passes") == 0 then hurry() end
  if not chosen() and not begun then
    if frame % 24 == 0 then key("4", true) elseif frame % 24 == 6 then key("4", false) end
    return
  end
  if not begun then begun = true; key("4", false); pinesy.mouse("move", 100, 100) end
  if peekw("passes") < 20 then return end
  t0 = t0 or now
  local t = now - t0
  if step == 0 then step = 1; check(peek("mouse_on") == 1, "the mouse is on"); x0 = peek("mouse_x"); y0 = peek("mouse_y"); pinesy.mouse("move", 130, 120)
  elseif step == 1 and t > 0.3 then step = 2
    check(peek("mouse_x") == x0 + 30, string.format("30 to the right: %d to %d", x0, peek("mouse_x")))
    check(peek("mouse_y") == y0 - 20, string.format("20 up: %d to %d", y0, peek("mouse_y")))
    b = peek("game", 24); g = peek("game", 10); pinesy.mouse("press", "left")
  elseif step == 2 and t > 1.3 then step = 3; pinesy.mouse("release", "left")
    check(peek("game", 24) < b, string.format("bullets %d to %d", b, peek("game", 24))); machine.video:snapshot()
    pinesy.mouse("press", "right")
  elseif step == 3 and t > 1.6 then step = 4; pinesy.mouse("release", "right")
    check(peek("game", 10) == g - 1, string.format("grenades %d to %d", g, peek("game", 10)))
    for i = 1, 6 do pinesy.mouse("move", (130 + i * 60) % 256, (120 + i * 60) % 256) end
  elseif step == 4 and t > 2 then step = 5; pinesy.mouse("move", 170, 120)
  elseif step == 5 and t > 2.2 then step = 6; pinesy.mouse("move", 240, 120)
  elseif step == 6 and t > 2.5 then step = 7; pinesy.mouse("move", 54, 120)
  elseif step == 7 and t > 2.8 then step = 8; check(peek("mouse_x") == 183, string.format("the right edge: %d", peek("mouse_x"))); say("done")
  end
end)
