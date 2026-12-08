-- Read-only, completed-frame first-person observer for test_view_distance.py.
-- Symbols are resolved from the exact canonical EXE's nm map.
local ffi = require('ffi')
local sym = dofile(assert(os.getenv('PS1_VIEW_LAYOUT'), 'missing PS1_VIEW_LAYOUT'))

local function ram(addr, size)
  local low = bit.band(addr, 0x1fffff)
  assert(addr >= 0x80000000 and addr < 0xa0200000 and low + size <= 0x200000,
         'view observer read outside main RAM')
  return ffi.cast('uint8_t*', PCSX.getMemPtr()) + low
end

local function u32(name, offset)
  return tonumber(ffi.cast('uint32_t*', ram(sym[name].addr + (offset or 0), 4))[0])
end

local function u16(name, offset)
  return tonumber(ffi.cast('uint16_t*', ram(sym[name].addr + offset, 2))[0])
end

return function(label, out)
  assert(label:match('^[%w_-]+$'), 'invalid view observation label')
  local values = {
    u32('g_loop_frames'), u32('s_view_dist'), u32('g_cam', 128),
    u32('g_cam', 24), tonumber(ram(sym.doomo_player.addr + 35, 1)[0]),
    u16('doomo_player', 20), u16('g_r3stats', 0), u16('g_r3stats', 2),
    u16('g_r3stats', 4), u16('g_r3stats', 10), u32('g_perf'),
    u32('g_r3stats', 16), u32('g_perf', 16), u32('g_perf', 20)
  }
  local f = assert(io.open(out .. '/' .. label .. '.vds', 'w'))
  for i, value in ipairs(values) do
    f:write(i > 1 and ' ' or '', tostring(value))
  end
  f:write('\n')
  assert(f:close())
  return string.format('frame=%d distance=%d far=%d polys=%d cpu_us=%d',
                      values[1], values[2], values[3], values[9], values[11])
end
