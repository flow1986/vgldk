	.module cart_test_probe
	.globl _probe_start, _probe_end

	.area _CODE
_probe_start:
	out (0x52), a
	ld hl, #0xbfc0
	ld de, #0xd900
	ld bc, #8
	ldir
	ld hl, #0xbff0
	ld bc, #8
	ldir
	ld a, #0x20
	out (0x52), a
	ret
_probe_end:
