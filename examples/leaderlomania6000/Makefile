OUT = out
ROOT = ../..
PYTHON ?= python3

.PHONY: all cart check
all: cart

$(OUT):
	mkdir -p $(OUT)

$(OUT)/crt0.rel: ../27c512_test_cart/crt0.s | $(OUT)
	sdasz80 -o $@ $<

$(OUT)/leaderlomania.ihx: leaderlomania.c ../../chat-sicherung/tts_units_custom_cut_20261227.h $(OUT)/crt0.rel $(ROOT)/include/arch/gl6000sl/lcd.h $(ROOT)/include/arch/gl6000sl/keyboard.h $(ROOT)/include/arch/gl6000sl/system.h
	sdcc -mz80 --std-c99 --opt-code-size --no-std-crt0 --code-loc 0x8020 --data-loc 0xc000 \
		-DVGLDK_SERIES=6000 -I$(ROOT)/include -o $@ $(OUT)/crt0.rel $<

check: $(OUT)/leaderlomania.ihx
	$(PYTHON) tests/test_cart.py $(OUT)/leaderlomania.ihx $(OUT)/leaderlomania.map

cart: check
	$(PYTHON) build_image.py $(OUT)/leaderlomania.ihx
