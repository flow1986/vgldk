	.module megacart_switch
	.globl _mega_menu, _mega_basic, _mega_diagnostic
	.area _CODE

_mega_menu:
	ld hl, #to_menu
	jr copy_switch
_mega_basic:
	ld hl, #to_basic
	jr copy_switch
_mega_diagnostic:
	ld hl, #to_diagnostic
copy_switch:
	di
	ld de, #0xda00
	ld bc, #7
	ldir
	jp 0xda00
to_menu:
	ld a, #0x23
	out (0x52), a
	jp 0x8004
to_basic:
	ld a, #0x20
	out (0x52), a
	jp 0x8007
to_diagnostic:
	ld a, #0x22
	out (0x52), a
	jp 0x8004
