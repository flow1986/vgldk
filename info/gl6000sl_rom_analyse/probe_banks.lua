-- Emulator-only probe. Restores every modified byte and bank selector.
local machine = manager.machine
local cpu = machine.devices[":maincpu"]
local io = cpu.spaces["io"]
local mem = cpu.spaces["program"]
local done = false

emu.register_frame_done(function()
  if done or machine.time:as_double() < 2 then return end
  done = true
  local old50, old53, old54 = io:read_u8(0x50), io:read_u8(0x53), io:read_u8(0x54)
  for _, bank in ipairs({0, 1, 31, 32, 63}) do
    io:write_u8(0x50, bank)
    local sum = 0
    for offset = 0, 255 do
      sum = (sum + (offset + 1) * mem:read_u8(offset)) & 0xffffffff
    end
    print(string.format("ROM bank=%02x weighted256=%08x", bank, sum))
  end
  io:write_u8(0x50, old50)

  local before = {}
  for bank = 0, 3 do
    io:write_u8(0x53, bank)
    before[bank] = mem:read_u8(0xc123)
  end
  for bank = 0, 3 do
    io:write_u8(0x53, bank)
    mem:write_u8(0xc123, 0x40 + bank)
  end
  for bank = 0, 3 do
    io:write_u8(0x53, bank)
    io:write_u8(0x54, bank)
    print(string.format("RAM bank=%d C=%02x E=%02x", bank,
      mem:read_u8(0xc123), mem:read_u8(0xe123)))
  end
  for bank = 0, 3 do
    io:write_u8(0x53, bank)
    mem:write_u8(0xc123, before[bank])
  end
  io:write_u8(0x53, old53)
  io:write_u8(0x54, old54)
end)
