	.module speech_test_crt0
	.globl _vgldk_init

	.area _HEADER (ABS)
	.org 0x8000
	.db 0x55, 0xaa, 0x59, 0x45
	di
	ld sp, #0xd000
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
