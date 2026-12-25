OUT = out
NAME = gl6000sl_tts
SPEECH = ../speech_test_gl6000sl
PYTHON ?= python3

.PHONY: all cart check generate-units FORCE
all: cart
cart: $(OUT)/gl6000sl-tts.bin

$(OUT):
	mkdir -p $(OUT)

$(OUT)/crt0.rel: $(SPEECH)/crt0.s | $(OUT)
	sdasz80 -o $@ $<

$(OUT)/$(NAME).ihx: $(NAME).c tts_units.h $(OUT)/crt0.rel ../../include/vgldk.h ../../include/stdiomin.h ../../include/arch/gl6000sl/system.h ../../include/arch/gl6000sl/lcd.h ../../include/arch/gl6000sl/keyboard.h
	sdcc -mz80 --std-c99 --no-std-crt0 --code-loc 0x8020 --data-loc 0xc000 \
		-DVGLDK_SERIES=6000 -I../../include -o $@ $(OUT)/crt0.rel $<

$(OUT)/gl6000sl-tts.bin: $(OUT)/$(NAME).ihx $(SPEECH)/build_image.py FORCE
	python3 $(SPEECH)/build_image.py $(OUT)/$(NAME).ihx $@

check: cart
	python3 tests/test_tts.py $(OUT)/gl6000sl-tts.bin $(OUT)/$(NAME).map

generate-units:
	$(PYTHON) -c 'import runpy; runpy.run_path("tools/generate_units.py", run_name="__main__")' --wizard "$(WIZARD)"
