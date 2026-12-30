	.module leader_speech_bank
	.globl _bank_stub_start, _bank_stub_end
	.globl _bank_number, _bank_address, _bank_buffer

	.area _CODE
_bank_stub_start:
	ld a, (_bank_number)
	out (0x52), a
	ld hl, (_bank_address)
	ld de, #_bank_buffer
	ld bc, #512
	ldir
	ld a, #0x20
	out (0x52), a
	ret
_bank_stub_end:
