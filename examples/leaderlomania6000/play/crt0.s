	.module leaderlomania_play_crt0
	.globl _vgldk_init
	.globl _stack_arena

	; Runs at 0x8000. Page 0 is then shown at 0x4000 too, where the common
	; code stays for good, and the other pages are switched at 0x8000.
	.area _HEADER (ABS)
	.org 0x8000
	.db 0x55, 0xaa, 0x59, 0x45
	di
	; The word processor's text is in RAM bank 3; never run on top of it.
	in a, (0x53)
	and #0x03
	cp #0x03
	jr nz, stack_init
	ld a, #0x01
	out (0x53), a
stack_init:
	ld sp, #0xd000
	ld hl, #_stack_arena
	ld de, #_stack_arena + 1
	ld bc, #767
	ld (hl), #0xa5
	ldir
	ld sp, #_stack_arena + 768
	; Port 0x55 bit 1 gives the window at 0x4000 to the cartridge. We run
	; from the cartridge at 0x8000, so bit 2 is set and bits 0 and 5 are
	; clear; if the port does not read back like that, start from 0x0c.
	in a, (0x55)
	ld b, a
	and #0x25
	cp #0x04
	ld a, b
	jr z, window_on
	ld a, #0x0c
window_on:
	or #0x02
	out (0x55), a
	ld a, #0x20
	out (0x51), a
	jp _vgldk_init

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
