-- harness.lua - headless PCSX-Redux test driver for the BOREagotchi PS1 build.
--
-- Loaded with `pcsx-redux -cli ... -dofile harness.lua` by run.py, which
-- passes everything through environment variables:
--   HARNESS_CMDS   low-level command file (one per line, see below)
--   HARNESS_OUT    output directory (screenshots, vram dumps, results)
--   HARNESS_FRAME  address (hex) of the game loop counter g_loop_frames:
--                  heartbeat (hang detection), frame rate, legacy sync
--   HARNESS_HCMD   address (hex) of the g_hcmd mailbox (src/hcmd.c), 0 = none
--   HARNESS_BEAT   address (hex) of g_io_beat (memory card I/O heartbeat)
--   HARNESS_STICK  address (hex) of g_pad_force (ST1: `stick` forces the sticks)
--   HARNESS_HANG   vsyncs without a new frame before declaring a hang
--
-- LOCKSTEP (builds with the g_hcmd mailbox, i.e. all current builds): the
-- game stops at the top of its loop whenever its loop counter reaches
-- `stop_at`; this script then applies pad changes, takes screenshots of
-- exactly that frame and runs mailbox commands before letting it go on.
-- A script therefore sees the same frames as the native runner:
--   waitf N           let the game run N more frames (game time)
--   down BUTTON       press and keep holding a pad button
--   up BUTTON         release it
--   shot NAME         the frame just drawn -> OUT/NAME.vram + .txt
--                     ("vram X Y W H"; run.py crops it to a PNG)
--   dshot NAME        what the video output shows (display area, one
--                     frame behind; checks display mode / position)
--   vram NAME         raw 1024x512 VRAM dump -> OUT/NAME.vram
--   fps NAME / fpsend NAME   measure the frame rate in between
--   hcmd CMD IARG HEX game-side command through the mailbox: scene, push,
--                     expect-scene, save, load, expect-save, type, log
--                     (HEX = string argument); waits for the reply,
--                     failures are logged as "HARNESS: FAIL: ..."
--   dismiss-dialog SCENE MAX press Cross while DIALOG is active, then verify SCENE
--   mark TEXT         log a marker line (run.py: no-stubs checkpoints)
--   observe LABEL     call the optional read-only HARNESS_OBSERVER after the GPU
--                     has finished this lockstep frame; an error fails the run
--   quit              exit the emulator (also done after the last command)
-- Legacy (no mailbox): `wait N` (vsyncs), `waitframe N` (absolute loop
-- counter), `shot` grabs the displayed picture (one frame behind).
-- Buttons: CROSS CIRCLE SQUARE TRIANGLE L1 R1 L2 R2 START SELECT UP DOWN
--          LEFT RIGHT.
local ffi = require('ffi')

local out = os.getenv('HARNESS_OUT') or '.'
local cmdfile = os.getenv('HARNESS_CMDS')
local frame_addr = tonumber(os.getenv('HARNESS_FRAME') or '0', 16) or 0
local hcmd_addr = tonumber(os.getenv('HARNESS_HCMD') or '0', 16) or 0
local beat_addr = tonumber(os.getenv('HARNESS_BEAT') or '0', 16) or 0
local stick_addr = tonumber(os.getenv('HARNESS_STICK') or '0', 16) or 0   -- ST1: g_pad_force
-- S2-10: g_busy_pics, pictures the game showed outside its loop (load fades, the loading screen over a save, a load
-- or a town build): fps / fpsend and the gaps count them with the loop's frames
local pics_addr = tonumber(os.getenv('HARNESS_PICS') or '0', 16) or 0
local hang_limit = tonumber(os.getenv('HARNESS_HANG') or '900')
local hoof_sample = tonumber(os.getenv('HARNESS_HOOF_SAMPLE') or '0', 16) or 0
local hoof_bios_pad = tonumber(os.getenv('HARNESS_HOOF_BIOS_PAD') or '0', 16) or 0
local hoof_trace = hoof_bios_pad ~= 0
local hoof_traced_frame, hoof_prev_sample = 0, 0
local observer_path = os.getenv('HARNESS_OBSERVER') or ''
local observer = observer_path ~= '' and dofile(observer_path) or nil

local cmds = {}
if cmdfile then
  for line in io.lines(cmdfile) do
    local op, arg = line:match('^(%S+)%s*(.*)$')
    if op then cmds[#cmds + 1] = { op = op, arg = arg } end
  end
end

local results = io.open(out .. '/harness_results.txt', 'w')
local function log(msg)
  print('HARNESS: ' .. msg)
  io.stdout:flush()
  if results then results:write(msg .. '\n'); results:flush() end
end

local B = PCSX.CONSTS.PAD.BUTTON
local function pad() return PCSX.SIO0.slots[1].pads[1] end
-- ST1 (run.py --analog-pad): port 1 is a DualShock that powers up digital, as the real one
if os.getenv('HARNESS_PAD') == 'analog' then
  PCSX.settings.pads[1].DeviceType = 'Analog'
  PCSX.settings.pads[1].Connected = true
  pad().setAnalogMode(false)
  pad().map()
end

local function ram(addr) -- byte pointer into main RAM (KSEG0/1 address)
  return ffi.cast('uint8_t*', PCSX.getMemPtr()) + bit.band(addr, 0x1fffff)
end

local function read_frame()
  if frame_addr == 0 then return 0 end
  return ffi.cast('uint32_t*', ram(frame_addr))[0]
end

-- frames + pictures shown outside the loop (S2-10): what fps / fpsend / gaps count
local function read_shown()
  local p = 0
  if pics_addr ~= 0 then p = ffi.cast('uint32_t*', ram(pics_addr))[0] end
  return read_frame() + p
end

-- g_hcmd layout (src/hcmd.c): 0 magic, 4 req, 8 ack, 12 status, 16 iarg,
-- 20 lock, 24 stop_at, 28 paused, 32 shot_y, 36 cmd[16], 52 arg[64],
-- 116 reply[64]
local H_REQ, H_ACK, H_STATUS, H_IARG = 4, 8, 12, 16
local H_LOCK, H_STOP, H_PAUSED, H_SHOTY = 20, 24, 28, 32
local H_CMD, H_ARG, H_REPLY = 36, 52, 116
local function hu32(off) return ffi.cast('uint32_t*', ram(hcmd_addr + off)) end
local function hstr(off, len)
  local p, t = ram(hcmd_addr + off), {}
  for i = 0, len - 1 do
    if p[i] == 0 then break end
    t[#t + 1] = string.char(p[i])
  end
  return table.concat(t)
end
local function hput(off, len, str)
  local p = ram(hcmd_addr + off)
  for i = 0, len - 1 do
    p[i] = i < #str and str:byte(i + 1) or 0
  end
end
local function unhex(h)
  return (h:gsub('%x%x', function(x) return string.char(tonumber(x, 16)) end))
end
local function mailbox_ready()
  return hcmd_addr ~= 0 and hu32(0)[0] == 0x444d4348
end

local function save_slice(path, slice)
  local f = Support.File.open(path, 'TRUNCATE')
  f:write(slice)
  f:close()
end

local idx = 1
local vsyncs = 0
local last_frame, last_change = -1, 0
local fps_start = {}
-- SP1 (T1): the vsyncs each frame took while the latest `fps` window is open (2 = 30 fps, 3 = a 50 ms frame,
-- 4+ = a visible hitch); `fpsend` logs them as a histogram with the worst frame
local gapt = nil
local prof = nil          -- PC sampler: { [pc] = hits } while profiling
local prof_n = 0
local done = false
local quit_at = nil
local lock = false        -- lockstep established
local lock_held = false   -- the game has stopped once (its EXE is fully loaded)
local base = 0            -- lockstep: loop counter the script stands at
local pending = nil       -- outstanding mailbox request
local stopped = 0         -- vsyncs the game spent stopped by lockstep
local wait_left = 0       -- legacy: vsyncs to wait
local wait_frame = nil    -- legacy: loop counter to wait for

-- Hoof builds have no lockstep mailbox: `press` holds a button for one loop
-- frame. A frame that runs long can start before the vblank that polls the
-- pad, so the down (or the next up) never reaches a pad_read and the press is
-- lost (PS1 GPU disc, district outing, Dec 19). With g_hoof_pad_sample, keep a
-- button down until the game has read it down, and up until it has read it
-- up. When the game already read it, as on every normal frame, nothing waits.
local HOOF_BIT = { UP = 0x1, DOWN = 0x2, LEFT = 0x4, RIGHT = 0x8, CROSS = 0x10, CIRCLE = 0x20,
                   L1 = 0x40, R1 = 0x80, START = 0x100, SELECT = 0x200, SQUARE = 0x400,
                   TRIANGLE = 0x800, L2 = 0x1000, R2 = 0x2000, L3 = 0x4000, R3 = 0x8000 }
local hoof_wait = nil      -- { bit, want, since }: wait for the game to read this state
local hoof_down = {}       -- buttons this script holds down
local function hoof_read()
  return tonumber(ffi.cast('uint32_t*', ram(hoof_sample))[0])
end
-- true when the command must wait for the game to read the pad first
local function hoof_hold_back(op, button)
  local bit_ = HOOF_BIT[button]
  if hoof_sample == 0 or lock or not bit_ then return false end
  if op == 'up' and not hoof_down[button] then return false end
  local seen = bit.band(hoof_read(), bit_) ~= 0
  -- before releasing, the down must have been read; before pressing again,
  -- the previous release must have been read
  local want = op == 'up'
  if seen == want then return false end
  hoof_wait = { bit = bit_, want = want, since = vsyncs }
  return true
end

-- PCSX.quit() is issued on a later vsync, outside the command loop
local function finish(code)
  if done then return end
  done = true
  if lock then hu32(H_LOCK)[0] = 0 end
  log(string.format('END vsyncs=%d frames=%d code=%d', vsyncs, read_frame(), code or 0))
  if results then results:close(); results = nil end
  quit_at = vsyncs + 2
end

local function shot(name, display)
  if lock and not display then
    -- the game is stopped right after drawing frame `base`: grab it from
    -- the framebuffer it was drawn into
    save_slice(out .. '/' .. name .. '.vram', PCSX.GPU.getVRAM())
    local f = io.open(out .. '/' .. name .. '.txt', 'w')
    f:write(string.format('vram 0 %d 320 240\n', hu32(H_SHOTY)[0]))
    f:close()
    log(string.format('shot %s frame=%d vsync=%d', name, read_frame(), vsyncs))
  else
    local ss = PCSX.GPU.takeScreenShot()
    save_slice(out .. '/' .. name .. '.raw', ss.data)
    local f = io.open(out .. '/' .. name .. '.txt', 'w')
    f:write(string.format('%d %d %s\n', ss.width, ss.height, tostring(ss.bpp)))
    f:close()
    log(string.format('shot %s %dx%d frame=%d vsync=%d (display)', name, ss.width,
                      ss.height, read_frame(), vsyncs))
  end
end

-- run commands until one needs game time to pass; returns false when the
-- script is over
local function step()
  while idx <= #cmds do
    local c = cmds[idx]
    idx = idx + 1
    if c.op == 'waitf' then
      local n = tonumber(c.arg) or 1
      if lock then
        base = base + n
        hu32(H_STOP)[0] = base
      else
        wait_frame = read_frame() + n
      end
      return true
    elseif c.op == 'wait' then
      wait_left = tonumber(c.arg) or 1
      return true
    elseif c.op == 'waitframe' then
      if not lock then
        wait_frame = tonumber(c.arg) or 1
        return true
      end
    elseif c.op == 'stick' then  -- ST1: on lx ly rx ry -> g_pad_force (src/pad.c)
      if stick_addr == 0 then
        log('FAIL: stick: no g_pad_force in this build')
      else
        local p, i = ffi.cast('int32_t*', ram(stick_addr)), 0
        for v in c.arg:gmatch('%-?%d+') do p[i] = tonumber(v); i = i + 1 end
      end
    elseif (c.op == 'down' or c.op == 'up') and hoof_hold_back(c.op, c.arg) then
      idx = idx - 1
      return true
    elseif c.op == 'down' then
      pad().setOverride(B[c.arg])
      hoof_down[c.arg] = true
      if hoof_trace then
        log(string.format('hoof input down %s next=%d vsync=%d', c.arg, read_frame()+1, vsyncs))
      end
    elseif c.op == 'up' then
      pad().clearOverride(B[c.arg])
      hoof_down[c.arg] = nil
      if hoof_trace then
        log(string.format('hoof input up %s next=%d vsync=%d', c.arg, read_frame()+1, vsyncs))
      end
    elseif c.op == 'shot' then
      shot(c.arg)
    elseif c.op == 'dshot' then
      shot(c.arg, true)
    elseif c.op == 'vram' then
      save_slice(out .. '/' .. c.arg .. '.vram', PCSX.GPU.getVRAM())
      log('vram ' .. c.arg)
    elseif c.op == 'observe' then
      if not lock or not observer then
        log('FAIL: observe requires lockstep and --observer')
      else
        local ok, result = pcall(observer, c.arg, out)
        log((ok and 'observe ' or 'FAIL: observe ') .. c.arg ..
            (result and ': ' .. tostring(result) or ''))
      end
    elseif c.op == 'fps' then
      fps_start[c.arg] = { v = vsyncs, f = read_shown(), s = stopped }
      gapt = { lf = read_shown(), lv = vsyncs, h = {}, mx = 0, at = 0 }
    elseif c.op == 'fpsend' then
      -- vsyncs while the harness held the game (screenshots, commands)
      -- do not count
      local s = fps_start[c.arg]
      if s then
        local dv, df = vsyncs - s.v - (stopped - s.s), read_shown() - s.f
        log(string.format('fps %s %.2f (%d frames / %d vsyncs)', c.arg,
                          dv > 0 and df * 60.0 / dv or 0, df, dv))
        if gapt then
          local parts = {}
          for g = 1, 200 do if gapt.h[g] then parts[#parts + 1] = string.format('%d:%d', g, gapt.h[g]) end end
          log(string.format('gaps %s vsyncs-per-frame histogram %s max %d (%.1f ms) at frame %d', c.arg,
                            table.concat(parts, ' '), gapt.mx, gapt.mx * 1000.0 / 60.0, gapt.at))
          gapt = nil
        end
      end
    elseif c.op == 'prof' then
      prof, prof_n = {}, 0
    elseif c.op == 'profend' then
      -- one PC (+ return address) sample per vsync while the game ran
      if prof then
        local f = io.open(out .. '/prof_' .. c.arg .. '.txt', 'w')
        for k, v in pairs(prof) do f:write(string.format('%s %d\n', k, v)) end
        f:close()
        log(string.format('profile %s: %d samples', c.arg, prof_n))
      end
      prof = nil
    elseif c.op == 'mark' then
      log('mark ' .. c.arg)
    elseif c.op == 'hcmd' or c.op == 'dismiss-dialog' then
      local name, iarg, arg, presses
      if c.op == 'dismiss-dialog' then
        arg, presses = c.arg:match('^(%S+)%s+(%d+)$')
        name, iarg, presses = 'expect-scene', 0, tonumber(presses)
      else
        local hex
        name, iarg, hex = c.arg:match('^(%S+)%s+(%-?%d+)%s*(%x*)$')
        arg = unhex(hex or '')
      end
      if not mailbox_ready() then
        log('FAIL: hcmd ' .. (name or c.arg) .. ': no g_hcmd mailbox in this build')
      else
        hput(H_CMD, 16, name)
        hput(H_ARG, 64, arg)
        ffi.cast('int32_t*', ram(hcmd_addr + H_IARG))[0] = tonumber(iarg)
        local req = hu32(H_REQ)[0] + 1
        hu32(H_REQ)[0] = req
        pending = { name = name, arg = arg, req = req, since = vsyncs, presses = presses }
        return true
      end
    elseif c.op == 'quit' then
      return false
    end
  end
  return false
end

local last_beat = -1
local function hang_check(f)
  local beat = beat_addr ~= 0 and ffi.cast('uint32_t*', ram(beat_addr))[0] or 0
  if f ~= last_frame or beat ~= last_beat then
    last_frame = f
    last_beat = beat
    last_change = vsyncs
    return false
  end
  -- (frame 0 = still booting: BIOS, disc, memory card scan; the overall
  -- run.py --timeout covers a hang there)
  if frame_addr ~= 0 and f > 0 and vsyncs - last_change > hang_limit and not pending then
    log(string.format('HANG: no new frame for %d vsyncs (frame=%d)', vsyncs - last_change, f))
    -- where the CPU is stuck (S2-12): pc / ra / sp and the stack words that
    -- look like return addresses (harness/prof.py-style lookup with the map)
    local r = PCSX.getRegisters()
    local sp = tonumber(r.GPR.n.sp)
    local words = {}
    for i = 0, 63 do
      local a = sp + i * 4
      if a >= 0x80000000 and a < 0x80200000 then
        local w = ffi.cast('uint32_t*', ram(a))[0]
        if w >= 0x80010000 and w < 0x80200000 and w % 4 == 0 then
          words[#words + 1] = string.format('%08x', tonumber(w))
        end
      end
    end
    log(string.format('HANG: pc=%08x ra=%08x sp=%08x stack-code %s', tonumber(r.pc),
      tonumber(r.GPR.n.ra), sp, table.concat(words, ' ')))
    local ss = PCSX.GPU.takeScreenShot()
    save_slice(out .. '/hang.raw', ss.data)
    local t = io.open(out .. '/hang.txt', 'w')
    t:write(string.format('%d %d %s\n', ss.width, ss.height, tostring(ss.bpp)))
    t:close()
    finish(3)
    return true
  end
  return false
end

local function on_vsync()
  vsyncs = vsyncs + 1
  if done then
    if quit_at and vsyncs >= quit_at then
      quit_at = nil
      PCSX.quit()
    end
    return
  end
  local f = read_frame()
  if hoof_trace and f > hoof_traced_frame then
    local sample = tonumber(ffi.cast('uint32_t*', ram(hoof_sample))[0])
    local raw = ram(hoof_bios_pad)
    log(string.format('hoof input frame=%d vsync=%d sample=%04x edges=%04x bios_now=%02x/%02x/%02x%02x',
      f, vsyncs, sample, bit.band(sample, bit.bnot(hoof_prev_sample)), raw[0], raw[1], raw[3], raw[2]))
    hoof_traced_frame, hoof_prev_sample = f, sample
  end
  -- a stopped game is not hung: only count while it is free running
  if lock and hu32(H_PAUSED)[0] ~= 0 then
    last_change = vsyncs
    stopped = stopped + 1
  end
  if hang_check(f) then return end
  if gapt then
    if lock and hu32(H_PAUSED)[0] ~= 0 then
      gapt.lv = gapt.lv + 1          -- stopped vsyncs do not count
    else
      local fs = read_shown()        -- S2-10: pictures outside the loop count as frames
      if fs ~= gapt.lf then
        local g = (vsyncs - gapt.lv) / math.max(1, fs - gapt.lf)
        g = math.floor(g + 0.5)
        for _ = 1, fs - gapt.lf do gapt.h[g] = (gapt.h[g] or 0) + 1 end
        if g > gapt.mx then gapt.mx = g; gapt.at = fs end
        gapt.lf = fs; gapt.lv = vsyncs
      end
    end
  end
  if prof and not (lock and hu32(H_PAUSED)[0] ~= 0) then
    local r = PCSX.getRegisters()
    local key = string.format('%08x %08x', tonumber(r.pc), tonumber(r.GPR.n.ra))
    prof[key] = (prof[key] or 0) + 1
    prof_n = prof_n + 1
  end

  if not lock and hcmd_addr ~= 0 then
    -- wait for the exe to be in RAM, then stop the game at the top of its
    -- first frame
    if not mailbox_ready() then return end
    hu32(H_STOP)[0] = 0
    hu32(H_LOCK)[0] = 1
    lock = true
    log('lockstep on')
  end
  if lock and not lock_held then
    -- the magic shows as soon as its 2 KB sector of the EXE is in RAM; when
    -- `lock` sits in the next sector, loading that one writes it back to 0
    -- (g_hcmd at 0x8013f7fc did: no stop, no shot, the language picker), so
    -- set it again on every vsync until the game has stopped once
    if hu32(H_PAUSED)[0] ~= 0 then lock_held = true else hu32(H_LOCK)[0] = 1 end
  end

  if pending then
    if hu32(H_ACK)[0] ~= pending.req then
      if vsyncs - pending.since > 3600 then
        log('FAIL: hcmd ' .. pending.name .. ' not acknowledged by the game')
        pending = nil
      end
      return
    end
    local ok = ffi.cast('int32_t*', ram(hcmd_addr + H_STATUS))[0] ~= 0
    local shown = pending.arg:gsub('\n', '\\n'):gsub('[%c]', '?')
    local reply = hstr(H_REPLY, 64)
    if not ok and pending.presses and pending.presses > 0 and reply == 'top DIALOG' then
      table.insert(cmds, idx, { op = 'dismiss-dialog', arg = pending.arg .. ' ' .. (pending.presses - 1) })
      table.insert(cmds, idx, { op = 'waitf', arg = '1' })
      table.insert(cmds, idx, { op = 'up', arg = 'CROSS' })
      table.insert(cmds, idx, { op = 'waitf', arg = '1' })
      table.insert(cmds, idx, { op = 'down', arg = 'CROSS' })
    else
      log(string.format('%shcmd %s %s -> %s', ok and '' or 'FAIL: ', pending.name, shown, reply))
    end
    pending = nil
  elseif lock then
    -- wait until the game stopped at the frame the script is at
    if hu32(H_PAUSED)[0] ~= base + 1 then return end
  else
    if hoof_wait then
      if (bit.band(hoof_read(), hoof_wait.bit) ~= 0) ~= hoof_wait.want then
        if vsyncs - hoof_wait.since < 120 then return end
        log(string.format('hoof input: the game did not read pad bit %04x as %s within 120 vsyncs',
                          hoof_wait.bit, hoof_wait.want and 'down' or 'up'))
      end
      hoof_wait = nil
    end
    if wait_frame then
      if frame_addr ~= 0 and f < wait_frame then return end
      wait_frame = nil
    end
    if wait_left > 0 then
      wait_left = wait_left - 1
      if wait_left > 0 then return end
    end
  end
  if not step() then finish(0) end
end

-- keep a reference: an unreferenced listener is garbage collected and stops
HARNESS_LISTENER = PCSX.Events.createEventListener('GPU::Vsync', on_vsync)

log(string.format('started, %d commands, frame counter at %08x, mailbox at %08x', #cmds,
                  frame_addr, hcmd_addr))
