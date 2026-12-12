	.module retention_fill
	.globl _retention_fill, _retention_fill_pattern
	.area _CODE

; The stack and C globals may be overwritten, including through bank aliases.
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
	ld a, h
	xor l
	xor b
	xor c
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
	jp 0x8004
