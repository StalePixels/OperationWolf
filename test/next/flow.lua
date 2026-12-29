-- The way through the game. opt.way=win: every stage is won soon after its start, to the end, the
-- name and the table. opt.way=lose: the player dies, goes on, and dies again. A picture every
-- opt.step seconds. opt.score is the first two digits of the last score. opt.stage is the first stage. Time runs opt.fast times faster while nothing is played.
local frame, begun, nextshot, stage, passes0, died = 0, false, 0, -1, 0, 0
local fast = tonumber(opt.fast or 2)
local from
frame_hook = emu.add_machine_frame_notifier(function()
  frame = frame + 1
  local now = machine.time:as_double()
  if now < 13 then return end
  if not begun then
    hurry()
    if chosen() then begun = true; key("1", false); if opt.stage then from = tonumber(opt.stage) end else key("1", frame % 24 < 6) end
    return
  end
  if from and peekw("passes") == 0 then poke("game", 3, from) end
  local t = peekw("ticks") + 6 * (fast - 1)
  if peekw("passes") == passes0 then poke("ticks", 0, t & 255); poke("ticks", 1, t >> 8 & 255) end
  passes0 = peekw("passes")
  local s = peek("game", 3)
  if s ~= stage then stage = s; start = passes0; say("%.1f stage %d score %02x%02x%02x damage %02x magazines %d hostages %d", now, s, peek("game", 0), peek("game", 1), peek("game", 2), peek("game", 13), peek("game", 11), peek("game", 4)) end
  if opt.way == "win" then
    if s < 6 and passes0 > start + 30 then for i = 7, 9 do poke("game", i, 0) end start = passes0 end
    if s == 4 then poke("game", 4, 3) end
    if s == 6 then key("SPACE", false); if frame % 100 < 5 then key("l", true) elseif frame % 100 == 5 then key("l", false) end
      if frame % 100 > 40 and frame % 100 < 60 then key("x", true) else key("x", false) end end
  else
    if passes0 > start + 40 and died < 2 then died = died + 1; start = passes0 + 100; poke("game", 13, 0x1A); say("%.1f dead", now) end
    if peek("game", 5) == 1 and died == 1 then if frame % 60 < 4 then key("SPACE", true) else key("SPACE", false) end end
    if died == 2 and frame % 100 < 5 then key("l", true) elseif died == 2 then key("l", false) end
  end
  if opt.score and (s == 6 or died == 2) then poke("game", 0, tonumber(opt.score)) end
  if now > nextshot then nextshot = now + tonumber(opt.step or 2); machine.video:snapshot() end
end)
