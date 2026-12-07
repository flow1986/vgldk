	.module megacart_basic_send
	.globl _basic_send, _serial_put
	.area _CODE
_basic_send:
	ld (0xd819), a
	dec sp
	ld hl, #0
	add hl, sp
	ld (hl), #1
	ld hl, #0xd819
	push hl
	call _serial_put
	pop hl
	inc sp
	ret
