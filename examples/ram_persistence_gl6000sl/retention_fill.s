	.module retention_fill
	.globl _retention_fill, _retention_fill_pattern, _after_fill
	.area _CODE

; All banked RAM, including the original stack, may be overwritten.
_retention_fill:
	di
	ld a, (_retention_fill_pattern)
	ld c, a
	in a, (0x53)
	ex af, af'
	ld b, #0
next_bank:
	ld a, b
	out (0x53), a
	ld hl, #0xc000
fill:
	ld a, c
	or a
	jr z, pattern1
	cp #0x55
	jr z, pattern2
	ld a, h
	xor l
	xor b
	xor #0xaa
	jr store
pattern1:
	ld a, l
	xor b
	jr store
pattern2:
	ld a, h
	xor b
	xor #0x55
store:
	ld (hl), a
	inc hl
	ld a, h
	cp #0xe0
	jr nz, fill
	inc b
	ld a, b
	cp #4
	jr nz, next_bank
	ex af, af'
	out (0x53), a
	ld sp, #0xd000
	jp _after_fill
