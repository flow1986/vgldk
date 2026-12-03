; GL6000SL page 2: BBCZ80-to-SDCC console bridge.
; Experimental; not a finished cartridge.
	.module ebasic6000_port2
	.globl _platform_init, _platform_putchar, _platform_clear
	.globl _platform_trap, _platform_getkey, _platform_readline, _platform_cli
	.globl _platform_char, _platform_timeout, _platform_buffer
	.globl _lcd_text_col, _lcd_text_row
	.globl _platform_poweroff, ASSEM, bank_jump1

	.area P2
	jp p2init
	jp oswrch
	jp osline
	jp osrdch
	jp oskey
	jp trapkey
	jp clrscreen
	jp putcsr
	jp getcsr
	jp ASSEM
	jp oscli

; Preserve both Z80 register sets across SDCC code.
.macro SAVE
	push	bc
	push	de
	push	hl
	push	ix
	push	iy
	exx
	push	bc
	push	de
	push	hl
	exx
	ex	af, af'
	push	af
	ex	af, af'
.endm

.macro RESTORE
	ex	af, af'
	pop	af
	ex	af, af'
	exx
	pop	hl
	pop	de
	pop	bc
	exx
	pop	iy
	pop	ix
	pop	hl
	pop	de
	pop	bc
.endm

p2init:
	SAVE
	push	af
	call	_platform_init
	pop	af
	RESTORE
	ret

oswrch:
	ld	(_platform_char), a
	SAVE
	push	af
	call	_platform_putchar
	pop	af
	RESTORE
	ret

osline:
	ld	(_platform_buffer), hl
	SAVE
	call	_platform_readline
	RESTORE
	ld	a, (_platform_char)
	cp	#27
	jr	nz, 1$
	ld	hl, #ESCAPE
	jp	bank_jump1
1$:
	xor	a
	ret

osrdch:
	push	hl
	ld	hl, #0xFFFF
	call	getkey
	pop	hl
	ret

oskey:
	ld	a, h
	or	l
	jr	z, getkey
	ld	hl, #not_implemented
	jp	bank_jump1
getkey:
	ld	(_platform_timeout), hl
	SAVE
	call	_platform_getkey
	RESTORE
	ld	a, (_platform_char)
	or	a
	ret	z
	scf
	ret

trapkey:
	SAVE
	call	_platform_trap
	RESTORE
	ret

clrscreen:
	SAVE
	call	_platform_clear
	RESTORE
	ret

oscli:
	ld	(_platform_buffer), hl
	SAVE
	call	_platform_cli
	RESTORE
	ld	a, (_platform_char)
	or	a
	ret	z
	cp	#1
	ld	hl, #bad_command
	jr	z, 1$
	ld	hl, #bad_parameter
1$:	jp	bank_jump1

putcsr:
	ld	a, d
	or	a
	jr	nz, 1$
	ld	a, e
	cp	#30
	jr	c, 2$
1$:	ld	a, #29
2$:	ld	(_lcd_text_col), a
	ld	a, h
	or	a
	jr	nz, 3$
	ld	a, l
	cp	#12
	jr	c, 4$
3$:	ld	a, #11
4$:	ld	(_lcd_text_row), a
	ret

getcsr:
	ld	a, (_lcd_text_col)
	ld	e, a
	ld	a, (_lcd_text_row)
	ld	l, a
	ld	d, #0
	ld	h, #0
	ret

_platform_poweroff:
	di
	ld	a, #1
	out	(0x12), a
1$:	halt
	jr	1$

	.globl not_implemented, bad_command, bad_parameter, ESCAPE
