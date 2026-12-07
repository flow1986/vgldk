	.module megacart_read
	.globl _cart_copy, _cart_address, _selected_rom_bank, _rom_block
	.area _CODE

_cart_copy:
	di
	ld hl, #reader
	ld de, #0xda00
	ld bc, #reader_end-reader
	ldir
	jp 0xda00
reader:
	ld a, (_selected_rom_bank)
	out (0x52), a
	ld hl, (_cart_address)
	ld de, #_rom_block
	ld bc, #128
	ldir
	ld a, #0x22
	out (0x52), a
	ret
reader_end:
