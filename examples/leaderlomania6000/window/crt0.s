; Starts at 0x8000, shows cartridge page 0 at 0x4000 too and jumps there.
	.module window_crt0
	.globl _vgldk_init
	.globl _diag

	.area _HEADER (ABS)
	.org 0x8000
	.db 0x55, 0xaa, 0x59, 0x45
	di
	; The word processor's text is in RAM bank 3; never run on top of it.
	in a, (0x53)
	and #0x03
	cp #0x03
	jr nz, start
	ld a, #0x01
	out (0x53), a
start:
	ld sp, #0xd000
	; Port 0x55 selects cartridge or ROM per window. We run from the
	; cartridge at 0x8000, so bit 2 is set and bits 0 and 5 are clear. If the
	; port does not read back like that, use 0x0c (known to work) as base.
	in a, (0x55)
	ld (_diag), a
	ld b, a
	and #0x25
	cp #0x04
	ld a, b
	jr z, enable
	ld a, #0x0c
enable:
	or #0x02
	out (0x55), a
	ld (_diag + 1), a
	ld a, #0x20
	out (0x51), a
	ld hl, (0x4000)
	ld (_diag + 2), hl
	ld hl, (0x4002)
	ld (_diag + 4), hl

	ld hl, #0x4000
	ld de, #0x8000
	ld b, #64
compare:
	ld a, (de)
	cp (hl)
	jr nz, failed
	inc hl
	inc de
	djnz compare
	jp _vgldk_init

	; The window does not show the cartridge: everything below runs at 0x8000.
failed:
	ld hl, #0xb000		; ready-made message screen
	ld de, #0xe000
	ld bc, #3000
	ldir
	ld ix, #0xe000 + 30 * 40
	ld hl, #_diag
	ld b, #6
values:
	push bc
	ld c, (hl)
	inc hl
	push hl
	ld a, c
	and #0x0f
	call glyph
	ex de, hl		; DE = right digit
	ld a, c
	rrca
	rrca
	rrca
	rrca
	and #0x0f
	call glyph		; HL = left digit
	push ix
	ld b, #6
row:
	ld a, (de)
	rrca
	rrca
	rrca
	rrca
	or (hl)
	ld 0 (ix), a
	inc hl
	inc de
	push bc
	ld bc, #30
	add ix, bc
	pop bc
	djnz row
	pop ix
	inc ix
	inc ix
	pop hl
	pop bc
	djnz values
wait_off:
	ld a, #0x7f
	out (0x40), a
	in a, (0x41)
	bit 0, a
	jr nz, wait_off
	ld a, #0x01
	out (0x12), a
off:
	halt
	jr off

glyph:				; A = 0..15, HL = its 6 rows at 0xbc00 + 6 * A
	add a, a
	ld l, a
	add a, a
	add a, l
	ld l, a
	ld h, #0xbc
	ret

	.area _HOME
	.area _CODE
	.area _INITIALIZER
	.area _GSINIT
	.area _GSFINAL
	.area _DATA
	.area _INITIALIZED
	.area _BSEG
	.area _BSS
	.area _HEAP
