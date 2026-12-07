	.module megacart_serial_bridge
	.globl _mega_serial_getchar
	.area _CODE

; Sample in the middle of each bit at the same modeled 9600 baud as TX.
; SDCC returns a 16-bit int in DE: -1 idle, -2 bad stop bit.
_mega_serial_getchar:
	in a, (0x21)
	bit 7, a
	jr nz, idle
	ld b, #73
start_delay:
	djnz start_delay
	ld c, #0
	ld b, #8
next_bit:
	in a, (0x21)
	rlca
	rr c
	ld d, #39
bit_delay:
	dec d
	jr nz, bit_delay
	djnz next_bit
	in a, (0x21)
	bit 7, a
	jr z, bad_stop
	ld e, c
	ld d, #0
	ret
idle:
	ld de, #0xffff
	ret
bad_stop:
	ld de, #0xfffe
	ret
