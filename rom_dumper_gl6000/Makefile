OUT = out
SDCC = sdcc

.PHONY: all image check FORCE
all: image
image: $(OUT)/rom-baseline.bin

$(OUT):
	mkdir -p $(OUT)

$(OUT)/crt0.rel: crt0.s | $(OUT)
	sdasz80 -o $@ $<

$(OUT)/main.ihx: main.c compat.h crt0.s $(OUT)/crt0.rel ../include/arch/gl6000sl/lcd.h ../include/arch/gl6000sl/keyboard.h ../include/arch/gl6000sl/softserial.h
	$(SDCC) -mz80 --std-c99 --no-std-crt0 --code-loc 0x8020 --data-loc 0xc000 \
		-DVGLDK_SERIES=6000 -I../include -o $@ $(OUT)/crt0.rel main.c

$(OUT)/rom-baseline.bin: $(OUT)/main.ihx build_image.py FORCE
	python3 build_image.py $(OUT)/main.ihx $@

check: image
	python3 -m unittest discover -s tests -v
