OUT = out
NAME = gl6000sl_speech_test

.PHONY: all cart check generate-german-samples generate-wizard-samples FORCE
all: cart
cart: $(OUT)/gl6000sl-sound-speech.bin

$(OUT):
	mkdir -p $(OUT)

$(OUT)/crt0.rel: crt0.s | $(OUT)
	sdasz80 -o $@ $<

$(OUT)/$(NAME).ihx: $(NAME).c german_tms_samples.h python_wizard_samples.h $(OUT)/crt0.rel ../../include/vgldk.h ../../include/stdiomin.h ../../include/arch/gl6000sl/system.h ../../include/arch/gl6000sl/lcd.h ../../include/arch/gl6000sl/keyboard.h
	sdcc -mz80 --std-c99 --no-std-crt0 --code-loc 0x8020 --data-loc 0xc000 \
		-DVGLDK_SERIES=6000 -I../../include -o $@ $(OUT)/crt0.rel $<

$(OUT)/gl6000sl-sound-speech.bin: $(OUT)/$(NAME).ihx build_image.py FORCE
	python3 build_image.py $(OUT)/$(NAME).ihx $@

check: cart
	python3 tests/test_cart.py $(OUT)/gl6000sl-sound-speech.bin $(OUT)/$(NAME).map

generate-german-samples:
	python3 tools/generate_german_tms_samples.py

generate-wizard-samples:
	python3 tools/generate_python_wizard_samples.py
