	.module megacart_serial_bridge
	.globl _mega_serial_getchar, _mega_serial_calibrate, _rx_bit_delay, _rx_start_delay
_rx_bit_delay = 0xd81e
_rx_start_delay = 0xd81f
	.area _CODE

; Measure four high bits of the ESP's 0x55 synchronization byte.
; Returns 1 on success, 0 if idle, -2 for a malformed pulse.
_mega_serial_calibrate:
	in a, (0x21)
	bit 7, a
	jp nz, cal_idle
	ld c, #255
cal_rise:
	in a, (0x21)
	bit 7, a
	jr nz, cal_high
	dec c
	jr nz, cal_rise
	jr cal_bad
cal_high:
	ld b, #0
	ld e, #4
cal_count:
	inc b
	jr z, cal_bad
	in a, (0x21)
	bit 7, a
	jr nz, cal_count
	dec e
	jr z, cal_measured
	ld c, #255
cal_next_rise:
	in a, (0x21)
	bit 7, a
	jr nz, cal_count
	dec c
	jr nz, cal_next_rise
	jr cal_bad
cal_measured:
	ld a, b
	cp #32
	jr c, cal_bad
	cp #184
	jr nc, cal_bad
	; 42 cycles per measurement loop, averaged over four bits.
	srl a
	ld d, a
	ld a, b
	srl a
	srl a
	srl a
	add a, d
	ld d, a
	ld a, b
	srl a
	srl a
	srl a
	srl a
	srl a
	add a, d
	sub #2
	ld (_rx_bit_delay), a
	ld d, a
	; First data bit is sampled 1.5 bit periods after the start edge.
	ld a, b
	ld e, a
	ld a, b
	srl a
	srl a
	srl a
	add a, e
	ld e, a
	ld a, b
	srl a
	srl a
	srl a
	srl a
	add a, e
	ld e, a
	ld a, b
	srl a
	srl a
	srl a
	srl a
	srl a
	add a, e
	sub #7
	ld (_rx_start_delay), a
	; Wait until the synchronization byte's stop bit has finished.
	ld c, #2
cal_tail:
	ld a, d
cal_tail_bit:
	dec a
	jr nz, cal_tail_bit
	dec c
	jr nz, cal_tail
	ld de, #1
	ret
cal_idle:
	ld de, #0
	ret
cal_bad:
	ld de, #0xfffe
	ret

; SDCC returns a 16-bit int in DE: -1 idle, -2 bad stop bit.
_mega_serial_getchar:
	in a, (0x21)
	bit 7, a
	jr nz, idle
	ld a, (_rx_start_delay)
	ld b, a
start_delay:
	djnz start_delay
	ld c, #0
	ld b, #8
next_bit:
	in a, (0x21)
	rlca
	rr c
	ld a, (_rx_bit_delay)
	ld d, a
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
