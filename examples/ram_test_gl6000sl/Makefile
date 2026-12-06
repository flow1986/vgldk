OUT = out
SDCC = sdcc

.PHONY: all cart check FORCE
all: cart
cart: $(OUT)/multi-test.bin

$(OUT):
	mkdir -p $(OUT)

$(OUT)/crt0.rel: ../27c512_test_cart/crt0.s | $(OUT)
	sdasz80 -o $@ $<

$(OUT)/full_test.rel: full_test.s | $(OUT)
	sdasz80 -o $@ $<

$(OUT)/ram_test.ihx: ram_test.c $(OUT)/crt0.rel $(OUT)/full_test.rel ../../include/arch/gl6000sl/system.h ../../include/arch/gl6000sl/lcd.h ../../include/arch/gl6000sl/keyboard.h ../../include/arch/gl6000sl/softserial.h
	$(SDCC) -mz80 --std-c99 --opt-code-size --no-std-crt0 --code-loc 0x8020 --data-loc 0xc000 \
		-DVGLDK_SERIES=6000 -I../../include -o $@ $(OUT)/crt0.rel $(OUT)/full_test.rel ram_test.c

$(OUT)/multi-test.bin: $(OUT)/ram_test.ihx build_image.py FORCE
	python3 build_image.py $< $@

check: cart
	python3 tests/test_ram.py
