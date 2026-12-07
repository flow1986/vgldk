-- Emulator-only: press one MegaCart menu key and report cartridge bank changes.
local machine = manager.machine
local cpu = machine.devices[":maincpu"]
local io = cpu.spaces["io"]
local wanted = os.getenv("MENU_KEY") or "1"
local fields = {}
for _, port in pairs(machine.ioport.ports) do
  for name, field in pairs(port.fields) do fields[name] = field end
end
assert(fields[wanted], "missing key: " .. wanted)
local pressed, released, reported = false, false, false
local count = 0
TAP = io:install_write_tap(0x52, 0x52, "bank", function(offset, data, mask)
  count = count + 1
  if count <= 12 then
    print(string.format("BANK %02x PC=%04x t=%.3f",
      data, cpu.state["PC"].value, machine.time:as_double()))
  end
  return data
end)

emu.register_frame_done(function()
  local t = machine.time:as_double()
  if t >= 1 and not pressed then
    fields[wanted]:set_value(1)
    pressed = true
    print("PRESS " .. wanted)
  elseif t >= 1.15 and not released then
    fields[wanted]:set_value(0)
    released = true
    print("RELEASE")
  elseif t >= 4 and not reported then
    reported = true
    print(string.format("FINAL PC=%04x SP=%04x BANK=%02x writes=%d",
      cpu.state["PC"].value, cpu.state["SP"].value, io:read_u8(0x52), count))
  end
end)
