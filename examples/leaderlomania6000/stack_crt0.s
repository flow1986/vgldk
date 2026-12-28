	.module leaderlomania_stack_crt0
	.globl _vgldk_init
	.globl _stack_arena

	.area _HEADER (ABS)
	.org 0x8000
	.db 0x55, 0xaa, 0x59, 0x45
	di
	ld sp, #0xd000
	jp stack_init

	.area _HOME
	.area _CODE
stack_init:
	ld hl, #_stack_arena
	ld de, #_stack_arena + 1
	ld bc, #767
	ld (hl), #0xa5
	ldir
	ld sp, #_stack_arena + 768
	jp _vgldk_init
	.area _INITIALIZER
	.area _GSINIT
	.area _GSFINAL
	.area _DATA
	.area _INITIALIZED
	.area _BSEG
	.area _BSS
	.area _HEAP
