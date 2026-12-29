	.module lm_bank
	.globl get_bank, set_bank, _current_bank

	; Common area: identical in all four banks, so switching here is safe.
	; SDCC's __banked call helper needs DE and HL preserved.
	.area _CODE
get_bank::
	ld a, (_current_bank)
	ret

set_bank::
	ld (_current_bank), a
	or #0x20
	out (0x52), a
	ret
