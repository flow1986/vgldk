local machine = manager.machine
local cpu = machine.devices[":maincpu"]
local io = cpu.spaces["io"]
local memory = cpu.spaces["program"]
local counts = {}
local reported = false
TAPS = {}

for _, port in ipairs({0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x0a, 0x0b, 0x10, 0x11, 0x12}) do
  counts[port] = {r = 0, w = 0}
  for _, op in ipairs({"r", "w"}) do
    local callback = function(offset, data, mask)
      counts[port][op] = counts[port][op] + 1
      if counts[port][op] <= 4 then
        print(string.format("%s port=%02x data=%02x PC=%04x t=%.4f", op,
          port, data, cpu.state["PC"].value, machine.time:as_double()))
      end
      return data
    end
    if op == "r" then
      TAPS[#TAPS + 1] = io:install_read_tap(port, port, "r" .. port, callback)
    else
      TAPS[#TAPS + 1] = io:install_write_tap(port, port, "w" .. port, callback)
    end
  end
end

emu.register_frame_done(function()
  if reported or machine.time:as_double() < 2 then return end
  reported = true
  print(string.format("FINAL PC=%04x SP=%04x marker=%02x",
    cpu.state["PC"].value, cpu.state["SP"].value, memory:read_u8(0xc123)))
  for _, port in ipairs({0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x0a, 0x0b, 0x10, 0x11, 0x12}) do
    local count = counts[port]
    if count.r > 0 or count.w > 0 then
      print(string.format("COUNT %02x r=%d w=%d", port, count.r, count.w))
    end
  end
end)
