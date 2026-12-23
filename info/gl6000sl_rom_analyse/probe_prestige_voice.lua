-- Emulator-only Prestige Elite BASIC input probe.
local machine = manager.machine
local cpu = machine.devices[":maincpu"]
local mem = cpu.spaces["program"]
local io = cpu.spaces["io"]
local fields = {}
for _, port in pairs(machine.ioport.ports) do
  for name, field in pairs(port.fields) do fields[name] = field end
end

local commands = {
  voice = {{"v"}, {"o"}, {"i"}, {"c"}, {"e"},
           {"Left Shift", "8"}, {"0"}, {"Left Shift", "9"}, {"Enter"}},
  print = {{"p"}, {"r"}, {"i"}, {"n"}, {"t"}, {"Space"}, {"1"}, {"Enter"}}
}
local mode = os.getenv("PRESTIGE_PROBE") or "voice"
assert(commands[mode], "PRESTIGE_PROBE must be voice or print")
local language = os.getenv("PRESTIGE_LANGUAGE") or "spanish"
assert(language == "spanish" or language == "english",
  "PRESTIGE_LANGUAGE must be spanish or english")

if language == "english" then
  local moves = 0
  MOUSE = io:install_read_tap(0x04, 0x04, "select_english",
    function(offset, data, mask)
      if machine.time:as_double() >= 21 and moves < 65 then
        moves = moves + 1
        return 0x90
      end
      return data
    end)
end

local function key_during(key, start, duration, now)
  if now >= start and now < start + duration then
    fields[key]:set_value(1)
  elseif now >= start + duration and now < start + duration + 0.2 then
    fields[key]:set_value(0)
  end
end

TAP = mem:install_write_tap(0xf988, 0xf988, "speech_far_pointer",
  function(offset, data, mask)
    local address = mem:read_u8(0xf985) | (mem:read_u8(0xf986) << 8)
      | (mem:read_u8(0xf987) << 16) | (data << 24)
    print(string.format("SPEECH far=%08x pc=%04x time=%.3f",
      address, cpu.state["PC"].value, machine.time:as_double()))
    return data
  end)

local captured = false
emu.register_frame_done(function()
  local t = machine.time:as_double()
  key_during("Enter", 4, 0.2, t)
  if language == "english" then
    key_during("Left mouse button", 25, 0.3, t)
  else
    key_during("Enter", 22, 0.3, t)
  end
  key_during("Business Basics", 28, 0.5, t)
  key_during("Down", 34, 0.3, t)
  key_during("Down", 35, 0.3, t)
  local offset = language == "english" and 1 or 0
  if language == "english" then key_during("Down", 36, 0.3, t) end
  key_during("Enter", 36 + offset, 0.3, t)
  key_during("Caps Lock", 39 + offset, 0.3, t)
  for i, keys in ipairs(commands[mode]) do
    for _, key in ipairs(keys) do
      key_during(key, 40 + offset + (i - 1) * 0.8, 0.3, t)
    end
  end
  if t >= 49 + offset and not captured then
    captured = true
    local filename = os.getenv("PRESTIGE_SNAPSHOT")
    if filename then
      for _, screen in pairs(machine.screens) do
        local err = screen:snapshot(filename)
        assert(not err, tostring(err))
      end
      print("SNAPSHOT " .. filename)
    end
  end
end)
