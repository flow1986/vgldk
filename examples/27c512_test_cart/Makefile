OUT = out
NAME = 27c512_test_cart

.PHONY: all cart check FORCE
all: cart
cart: $(OUT)/27c512-test.bin

$(OUT):
	mkdir -p $(OUT)

$(OUT)/crt0.rel: crt0.s | $(OUT)
	sdasz80 -o $@ $<

$(OUT)/probe.rel: probe.s | $(OUT)
	sdasz80 -o $@ $<

$(OUT)/$(NAME).ihx: $(NAME).c $(OUT)/crt0.rel $(OUT)/probe.rel ../../include/vgldk.h ../../include/stdiomin.h ../../include/arch/gl6000sl/system.h ../../include/arch/gl6000sl/lcd.h ../../include/arch/gl6000sl/keyboard.h
	sdcc -mz80 --std-c99 --no-std-crt0 --code-loc 0x8020 --data-loc 0xc000 \
		-DVGLDK_SERIES=6000 -I../../include -o $@ $(OUT)/crt0.rel $(OUT)/probe.rel $<

$(OUT)/27c512-test.bin: $(OUT)/$(NAME).ihx build_image.py FORCE
	python3 build_image.py $(OUT)/$(NAME).ihx $@

check: cart
	python3 tests/test_cart.py $(OUT)/27c512-test.bin $(OUT)/$(NAME).map
