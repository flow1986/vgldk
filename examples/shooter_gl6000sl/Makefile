OUT = out
SDCC = sdcc

.PHONY: all cart check FORCE
all: cart
cart: $(OUT)/shooter.bin

$(OUT):
	mkdir -p $(OUT)

$(OUT)/crt0.rel: ../27c512_test_cart/crt0.s | $(OUT)
	sdasz80 -o $@ $<

$(OUT)/sprites.rel: ../../ebasic6000/sprites.c ../../ebasic6000/sprites.h | $(OUT)
	$(SDCC) -mz80 --std-c99 --opt-code-size -c $< -o $@

$(OUT)/shooter.ihx: shooter.c ../../ebasic6000/sprites.h $(OUT)/crt0.rel $(OUT)/sprites.rel ../../include/arch/gl6000sl/system.h ../../include/arch/gl6000sl/lcd.h ../../include/arch/gl6000sl/keyboard.h
	$(SDCC) -mz80 --std-c99 --opt-code-size --no-std-crt0 --code-loc 0x8020 --data-loc 0xc000 \
		-DVGLDK_SERIES=6000 -I../../include -o $@ $(OUT)/crt0.rel $(OUT)/sprites.rel shooter.c

$(OUT)/shooter.bin: $(OUT)/shooter.ihx build_image.py FORCE
	python3 build_image.py $< $@

check: cart
	python3 tests/test_shooter.py
