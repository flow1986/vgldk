; GL6000SL bank trampolines, adapted from Santiago Crespo's genio1.s.
; Original copyright (C) 2026 Santiago Crespo, SPDX-License-Identifier: 0BSD.
;
; Experimental: copy bank_start..bank_end to BANK_RAM before calling the
; exported RAM entry points. The caller must map cartridge ROM at 8000-BFFF
; and keep interrupts disabled while these routines are in use. BANK_RAM is
; provisional until the complete 6000SL RAM layout has been established.

	.module ebasic6000_bank
	.globl bank_start, bank_end, bank_size, bank_far, bank_call1, bank_jump1, R_CALL1

BANK_RAM = 0xDA80
BANK_PORT = 0x52
BANK_PAGE1 = 0x20
BANK_PAGE2 = 0x21

	.area BANK
bank_start:
; HL = page-2 address; original HL above the return address on the stack.
bank_far_impl:
	ld	(BANK_RAM+far_target-bank_start+1), hl
	pop	hl
	push	af
	ld	a, #BANK_PAGE2
	out	(BANK_PORT), a
	pop	af
far_target:
	call	0
	push	af
	ld	a, #BANK_PAGE1
	out	(BANK_PORT), a
	pop	af
	ret

; HL = page-1 address; original HL above the return address on the stack.
bank_call1_impl:
	ld	(BANK_RAM+call1_target-bank_start+1), hl
	pop	hl
	push	af
	ld	a, #BANK_PAGE1
	out	(BANK_PORT), a
	pop	af
call1_target:
	call	0
	push	af
	ld	a, #BANK_PAGE2
	out	(BANK_PORT), a
	pop	af
	ret

; Jump from page 2 to page 1. As in eBASIC, A is overwritten.
bank_jump1_impl:
	ld	a, #BANK_PAGE1
	out	(BANK_PORT), a
	jp	(hl)
bank_end:

bank_far == BANK_RAM+bank_far_impl-bank_start
bank_call1 == BANK_RAM+bank_call1_impl-bank_start
bank_jump1 == BANK_RAM+bank_jump1_impl-bank_start
bank_size == bank_end-bank_start
R_CALL1 == bank_call1
