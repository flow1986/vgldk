# GL6000SL Power-Off Session - 2026-11-28

The upstream VGLDK [power-off change](https://github.com/hotkeymuc/vgldk/commit/894e57e15e77d838a64677d86cd34764073cd2b6)
introduced a `poweroff()` routine for GL2000/GL4000, verified there on a
Spanish Genio 2000. It disables interrupts, writes `0x01` to port `0x12`, and
halts in a loop: `F3 3E 01 D3 12 76 18 FD`.

The user tested this exact sequence on their real German GL6000SL with the
custom test cartridge and reported that power-off worked. This resolves the
previously reported inability to switch off while using that custom cartridge;
the result does not establish behavior on other models or cartridges.

`include/arch/gl6000sl/system.h` now exposes `poweroff()` with this sequence.
It does not return. Programs must detect the OFF key themselves and call it;
the keyboard driver does not automatically power off. GL6000SL startup still
jumps to `main()`, so returning from `main()` is not supported. This differs
from the upstream GL2000/GL4000 change, which calls `main()` and powers off
when it returns.

`examples/poweroff_gl6000sl/` contains the cartridge with both a menu selection
and direct OFF-key detection (matrix scancode `0x38`); both call `poweroff()`.
`examples/keyboard_test_gl6000sl/` also uses the shared routine instead of its
previous unsuccessful port-`0x55` experiment.

Earlier tests of `OUT 0x0B, 0x00` and `OUT 0x55, 0xFC` did not power off the
real GL6000SL, as recorded in
[the keyboard session](2026-09-15_gl6000sl_keyboard_session.md).
MAME does not model the power latch and cannot establish physical shutdown.
