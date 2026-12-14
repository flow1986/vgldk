OUT = out
ROOT = ../..

.PHONY: all cart check
all: cart

$(OUT):
	mkdir -p $(OUT)

$(OUT)/crt0.rel: ../27c512_test_cart/crt0.s | $(OUT)
	sdasz80 -o $@ $<

$(OUT)/rally.ihx: rally.c $(OUT)/crt0.rel $(ROOT)/include/arch/gl6000sl/keyboard.h $(ROOT)/include/arch/gl6000sl/lcd.h $(ROOT)/include/arch/gl6000sl/system.h
	sdcc -mz80 --std-c99 --opt-code-size --no-std-crt0 --code-loc 0x8020 --data-loc 0xc000 \
		-DVGLDK_SERIES=6000 -I$(ROOT)/include -o $@ $(OUT)/crt0.rel $<

check: $(OUT)/rally.ihx
	python3 tests/test_rally.py $(OUT)/rally.ihx $(OUT)/rally.map

cart: check
	python3 build_image.py $(OUT)/rally.ihx
