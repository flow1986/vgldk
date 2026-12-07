; GL6000SL page 1: BBCZ80 cartridge entry and hardware interface.
; Adapted from eBASIC genio1.s by Santiago Crespo, copyright (C) 2026,
; SPDX-License-Identifier: 0BSD. This is a modified source.
;
; Work in progress: this file is not a complete cartridge.

	.module ebasic6000_port1
	.globl START, USER, ESCAPE, EXTERR
	.globl bank_start, bank_size, bank_far
	.globl OSINIT, OSRDCH, OSWRCH, OSLINE, OSSAVE, OSLOAD, OSOPEN, OSSHUT
	.globl OSBGET, OSBPUT, OSSTAT, GETEXT, GETPTR, PUTPTR, PROMPT, RESET
	.globl LTRAP, OSCLI, TRAP, OSKEY, OSCALL
	.globl CLRSCN, PUTCSR, GETCSR, PUTIME, GETIME, BYE, ASSEM
	.globl SOUND, ENVEL, WAIT, MODE, CLG, GCOL, MOVE, DRAW, PLOT, FILL, LINE, CIRCLE, ELLIPS
	.globl RECTAN, ORIGIN, POINT, CSRON, CSROFF, MODEFN, WIDFN, ADVAL
	.globl COLOUR, TINT, TINTFN, MOUSE, SYS, PUTIMS, GETIMS
	.globl not_implemented, bad_command, bad_parameter, bad_graphics
	.globl VAR, ZERO, STOREN, COMMA, XEQ

BANK_RAM = 0xDA80
BASIC_HIMEM = 0xD000
BREAK_FLAG = 0xD800

	.area CODE
	.db 0x55, 0xAA, 0x59, 0x45
	jp	menu
	jp	basic_start
basic_start:
	di
	ld	sp, #BASIC_HIMEM
	ld	hl, #bank_start
	ld	de, #BANK_RAM
	ld	bc, #bank_size
	ldir
	xor	a
	ld	(BREAK_FLAG), a
	call	p2init
	jp	START

menu:
	di
	ld	hl, #menu_switch
	ld	de, #0xDA00
	ld	bc, #menu_switch_end-menu_switch
	ldir
	jp	0xDA00
menu_switch:
	ld	a, #0x23
	out	(0x52), a
	jp	0x8004
menu_switch_end:

; A page-2 slot is a JP instruction at 8000+3*n.
.macro FAR name, n
name:	push	hl
	ld	hl, #0x8000+3*n
	jp	bank_far
.endm

	FAR p2init, 0
	FAR OSWRCH, 1
	FAR OSLINE, 2
	FAR OSRDCH, 3
	FAR OSKEY, 4
	FAR trapkey, 5
	FAR CLRSCN, 6
	FAR PUTCSR, 7
	FAR GETCSR, 8
	FAR ASSEM, 9
	FAR OSCLI, 10
	FAR MOVE, 11
	FAR DRAW, 12
	FAR PLOT, 13
	FAR LINE, 14
	FAR CLG, 15
	FAR p2prompt, 16
	FAR SOUND, 17

OSINIT:
	ld	de, #BASIC_HIMEM
	ld	hl, #USER
	xor	a
	ret

PROMPT:
	push	af
	call	p2prompt
	ld	a, (0xD801)
	or	a
	jr	nz, 1$
	ld	a, #'>'
	call	OSWRCH
1$:
	pop	af
	ret

TRAP:
	call	trapkey
LTRAP:
	ld	a, (BREAK_FLAG)
	or	a
	ret	z
	xor	a
	ld	(BREAK_FLAG), a
	jp	ESCAPE

; There is no independent hardware cursor.
CSRON:
CSROFF:
RESET:
OSCALL:
OSSHUT:
	ret

OSOPEN:
	xor	a
	ret

; Unimplemented services fail explicitly until their 6000SL adapters exist.
OSBGET:
OSBPUT:
OSSTAT:
GETEXT:
GETPTR:
PUTPTR:
	ld	a, #214
	call	EXTERR
	.ascii	"No filing system"
	.db	0

OSSAVE:
	ld	a, #0
	jr	file_service
OSLOAD:
	ld	a, #1
file_service:
	ld	(0xD81D), a
	ld	(0xD810), hl
	ld	(0xD812), de
	ld	(0xD814), bc
	or	a
	ld	hl, #save_switch
	jr	z, file_copy
	ld	hl, #load_switch
file_copy:
	ld	de, #0xDB00
	ld	bc, #file_switch_size
	ldir
	call	0xDB00
	ld	a, (0xD81D)
	or	a
	call	nz, CLRSCN
	ld	a, (0xD816)
	or	a
	jr	nz, file_error
	scf
	ret
file_error:
	ld	a, #214
	call	EXTERR
	.ascii	"ESP file transfer failed"
	.db	0
save_switch:
	ld	a, #0x22
	out	(0x52), a
	call	0x8020
	ld	a, #0x20
	out	(0x52), a
	ret
save_switch_end:
load_switch:
	ld	a, #0x22
	out	(0x52), a
	call	0x8023
	ld	a, #0x20
	out	(0x52), a
	ret
file_switch_size == save_switch_end-save_switch

bad_command:
	ld	a, #254
	call	EXTERR
	.ascii	"Bad command"
	.db	0
bad_parameter:
	ld	a, #16
	call	EXTERR
	.ascii	"Bad sprite parameter"
	.db	0
bad_graphics:
	ld	a, #16
	call	EXTERR
	.ascii	"Bad graphics parameter"
	.db	0

ENVEL:
WAIT:
MODE:
GCOL:
FILL:
CIRCLE:
ELLIPS:
RECTAN:
ORIGIN:
POINT:
MODEFN:
WIDFN:
ADVAL:
COLOUR:
TINT:
TINTFN:
SYS:
PUTIMS:
GETIMS:
PUTIME:
GETIME:
not_implemented:
	xor	a
	call	EXTERR
	.ascii	"Not implemented"
	.db	0

BYE:
	jp	menu

; MOUSE returns the raw hardware counters and the two button bits.
MOUSE:
	in	a, (0x04)
	ld	(0xD81A), a
	in	a, (0x05)
	ld	(0xD81B), a
	in	a, (0x21)
	and	#0x18
	rrca
	rrca
	rrca
	ld	(0xD81C), a
	ld	hl, #0xD81A
	call	mouse_store
	call	COMMA
	ld	hl, #0xD81B
	call	mouse_store
	call	COMMA
	ld	hl, #0xD81C
	call	mouse_store
	jp	XEQ
mouse_store:
	push	hl
	call	VAR
	or	a
	jp	m, mouse_type_error
	push	af
	call	ZERO
	pop	af
	pop	hl
	push	af
	ld	a, (hl)
	ld	hl, #0
	exx
	ld	l, a
	exx
	pop	af
	call	STOREN
	ret
mouse_type_error:
	ld	a, #6
	call	EXTERR
	.ascii	"Mouse needs numeric variables"
	.db	0
