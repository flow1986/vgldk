	.module full_test
	.globl _full_mask, _full_fail, _full_done, _full_test, _full_verify55
	.area _CODE

; No stack or C globals may be touched while a tested bank is mapped.
.macro CONST_TEST value, fill, verify, good
	ld hl, #0xc000
fill:
	ld (hl), #value
	inc hl
	ld a, h
	cp #0xe0
	jr nz, fill
	ld hl, #0xc000
verify:
	ld a, (hl)
	cp #value
	jr z, good
	ld a, d
	or e
	ld d, a
good:
	inc hl
	ld a, h
	cp #0xe0
	jr nz, verify
.endm

.macro ADDRESS_TEST reg, fill, verify, good
	ld hl, #0xc000
fill:
	ld (hl), reg
	inc hl
	ld a, h
	cp #0xe0
	jr nz, fill
	ld hl, #0xc000
verify:
	ld a, (hl)
	cp reg
	jr z, good
	ld a, d
	or e
	ld d, a
good:
	inc hl
	ld a, h
	cp #0xe0
	jr nz, verify
.endm

_full_test:
	di
	ld a, (_full_mask)
	ld c, a
	in a, (0x53)
	ex af, af'
	ld b, #0
	ld d, #0
	ld e, #1
next_bank:
	ld a, c
	and e
	jp z, skip_bank
	ld a, b
	out (0x53), a
	CONST_TEST 0x00, fill00, verify00, good00
	CONST_TEST 0xff, fillff, verifyff, goodff
	CONST_TEST 0xaa, fillaa, verifyaa, goodaa
	CONST_TEST 0x55, fill55, _full_verify55, good55
	ADDRESS_TEST l, filllo, verifylo, goodlo
	ADDRESS_TEST h, fillhi, verifyhi, goodhi
skip_bank:
	sla e
	inc b
	ld a, b
	cp #4
	jp nz, next_bank
	ex af, af'
	out (0x53), a
	ld sp, #0xd000
	ld a, c
	ld (_full_mask), a
	ld a, d
	ld (_full_fail), a
	jp _full_done
