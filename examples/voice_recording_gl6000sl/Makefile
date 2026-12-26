OUT = out
SPEECH = ../speech_test_gl6000sl
PYTHON ?= python3

.PHONY: all cart check generate FORCE
all: cart
cart: $(OUT)/gl6000sl-eigene-stimme.bin

$(OUT):
	mkdir -p $(OUT)

$(OUT)/crt0.rel: $(SPEECH)/crt0.s | $(OUT)
	sdasz80 -o $@ $<

$(OUT)/gl6000sl_voice.ihx: gl6000sl_voice.c voice_sample.h $(OUT)/crt0.rel ../../include/vgldk.h ../../include/stdiomin.h ../../include/arch/gl6000sl/system.h ../../include/arch/gl6000sl/lcd.h ../../include/arch/gl6000sl/keyboard.h
	sdcc -mz80 --std-c99 --no-std-crt0 --code-loc 0x8020 --data-loc 0xc000 \
		-DVGLDK_SERIES=6000 -I../../include -o $@ $(OUT)/crt0.rel $<

$(OUT)/gl6000sl-eigene-stimme.bin: $(OUT)/gl6000sl_voice.ihx $(SPEECH)/build_image.py FORCE
	python3 $(SPEECH)/build_image.py $(OUT)/gl6000sl_voice.ihx $@

generate:
	$(PYTHON) generate_voice.py --wizard "$(WIZARD)"

check: cart
	python3 test_voice.py $(OUT)/gl6000sl-eigene-stimme.bin $(OUT)/gl6000sl_voice.map
