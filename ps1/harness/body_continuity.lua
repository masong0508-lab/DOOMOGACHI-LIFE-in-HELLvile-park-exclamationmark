-- Read-only observer for test_body_continuity.py. Called only while hcmd_poll
-- has stopped between game ticks and DrawSync has completed the latest frame.
-- Addresses come from this disc's nm map; there are no guessed load addresses.
local ffi = require('ffi')
local layout = assert(os.getenv('PS1_BODY_LAYOUT'), 'missing PS1_BODY_LAYOUT')
local sym = dofile(layout)

local function ram(addr, size)
  local low = bit.band(addr, 0x1fffff)
  assert(addr >= 0x80000000 and addr < 0xa0200000 and low + size <= 0x200000,
         'body observer read outside main RAM')
  return ffi.cast('uint8_t*', PCSX.getMemPtr()) + low
end

local function u32(addr)
  return tonumber(ffi.cast('uint32_t*', ram(addr, 4))[0])
end

local function word(value)
  return ffi.string(ffi.new('uint32_t[1]', value), 4)
end

return function(label, out)
  assert(label:match('^[%w_-]+$'), 'invalid body observation label')
  local frame = u32(sym.g_loop_frames.addr)
  local count = u32(sym.ow_bb_count.addr)
  local npcs = u32(sym.ow_npc_count.addr)
  local current = u32(sym.g_cur.addr)
  assert(count > 0 and count <= 120 and npcs <= 40 and current <= 1,
         'unexpected overworld/frame layout')
  local bb = u32(sym.doomo_frame_bb.addr)
  local npc = u32(sym.ow_scr.addr)
  local prim = sym.s_prim.addr + (1 - current) * (sym.s_prim.size / 2)
  local used = u32(sym.g_perf.addr + 16)
  assert(used > 0 and used <= sym.s_prim.size / 2, 'invalid primitive byte count')
  assert(u32(sym.g_prim_ptr.addr) == prim + used, 'primitive buffer does not match completed frame')
  local f = assert(io.open(out .. '/' .. label .. '.bct', 'wb'))
  f:write('BCT1')
  local function section(tag, addr, size)
    f:write(tag, word(addr), word(size), ffi.string(ram(addr, size), size))
  end
  f:write('META', word(0), word(20), word(frame), word(count), word(npcs), word(bb), word(npc))
  for _, item in ipairs({{'OWST', 'ow'}, {'ENTR', 'ent'}, {'POOL', 'pool'},
                        {'TEXE', 's_images'}, {'PAGE', 's_page'}, {'PERF', 'g_perf'},
                        {'R3ST', 'g_r3stats'}}) do
    local s = sym[item[2]]
    section(item[1], s.addr, s.size)
  end
  section('CAMR', sym.g_cam.addr, 132)
  section('NPCS', npc, npcs * 40)
  section('BILL', bb, count * 20)
  section('PRIM', prim, used)
  assert(f:close())
  -- Use the same documented Slice writer as harness.lua's existing VRAM shot.
  local v = Support.File.open(out .. '/' .. label .. '.bvr', 'TRUNCATE')
  v:write(PCSX.GPU.getVRAM())
  v:close()
  return string.format('frame=%d billboards=%d residents=%d prim_bytes=%d', frame, count, npcs, used)
end
