OUT = out
NAME = gl6000sl_tts
SPEECH = ../speech_test_gl6000sl
PYTHON ?= python3

.PHONY: all cart check human-cart check-human piper-cart check-piper generate-units generate-human-units generate-piper-units FORCE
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

$(OUT)/gl6000sl_tts_human.ihx: $(NAME).c tts_units_human.h $(OUT)/crt0.rel ../../include/vgldk.h ../../include/stdiomin.h ../../include/arch/gl6000sl/system.h ../../include/arch/gl6000sl/lcd.h ../../include/arch/gl6000sl/keyboard.h
	sdcc -mz80 --std-c99 --no-std-crt0 --code-loc 0x8020 --data-loc 0xc000 \
		-DVGLDK_SERIES=6000 -DTTS_HUMAN_VOWELS -I../../include -o $@ $(OUT)/crt0.rel $<

$(OUT)/gl6000sl-tts-human.bin: $(OUT)/gl6000sl_tts_human.ihx $(SPEECH)/build_image.py FORCE
	python3 $(SPEECH)/build_image.py $(OUT)/gl6000sl_tts_human.ihx $@

human-cart: $(OUT)/gl6000sl-tts-human.bin

check-human: human-cart
	python3 tests/test_tts.py $(OUT)/gl6000sl-tts-human.bin $(OUT)/gl6000sl_tts_human.map
	python3 tests/test_human_units.py $(OUT)/gl6000sl-tts-human.bin $(OUT)/gl6000sl_tts_human.map

$(OUT)/gl6000sl_tts_piper.ihx: $(NAME).c tts_units_piper.h $(OUT)/crt0.rel ../../include/vgldk.h ../../include/stdiomin.h ../../include/arch/gl6000sl/system.h ../../include/arch/gl6000sl/lcd.h ../../include/arch/gl6000sl/keyboard.h
	sdcc -mz80 --std-c99 --no-std-crt0 --code-loc 0x8020 --data-loc 0xc000 \
		-DVGLDK_SERIES=6000 -DTTS_PIPER -I../../include -o $@ $(OUT)/crt0.rel $<

$(OUT)/gl6000sl-tts-piper.bin: $(OUT)/gl6000sl_tts_piper.ihx $(SPEECH)/build_image.py FORCE
	python3 $(SPEECH)/build_image.py $(OUT)/gl6000sl_tts_piper.ihx $@

piper-cart: $(OUT)/gl6000sl-tts-piper.bin

check-piper: piper-cart
	python3 tests/test_tts.py $(OUT)/gl6000sl-tts-piper.bin $(OUT)/gl6000sl_tts_piper.map
	python3 tests/test_piper_units.py $(OUT)/gl6000sl-tts-piper.bin $(OUT)/gl6000sl_tts_piper.map

.PHONY: selected-cart check-selected generate-selected-units generate-selected-sentences
$(OUT)/gl6000sl_tts_selected.ihx: $(NAME).c tts_units_selected.h tts_sentences_selected.h $(OUT)/crt0.rel ../../include/vgldk.h ../../include/stdiomin.h ../../include/arch/gl6000sl/system.h ../../include/arch/gl6000sl/lcd.h ../../include/arch/gl6000sl/keyboard.h
	sdcc -mz80 --std-c99 --no-std-crt0 --code-loc 0x8020 --data-loc 0xc000 \
		-DVGLDK_SERIES=6000 -DTTS_SELECTED -I../../include -o $@ $(OUT)/crt0.rel $<

$(OUT)/gl6000sl-tts-selected.bin: $(OUT)/gl6000sl_tts_selected.ihx $(SPEECH)/build_image.py FORCE
	python3 $(SPEECH)/build_image.py $(OUT)/gl6000sl_tts_selected.ihx $@

selected-cart: $(OUT)/gl6000sl-tts-selected.bin

check-selected: selected-cart
	python3 tests/test_tts.py $(OUT)/gl6000sl-tts-selected.bin $(OUT)/gl6000sl_tts_selected.map
	python3 tests/test_piper_units.py $(OUT)/gl6000sl-tts-selected.bin $(OUT)/gl6000sl_tts_selected.map --selected

generate-selected-units:
	$(PYTHON) -c 'import runpy; runpy.run_path("tools/generate_selected_units.py", run_name="__main__")' --wizard "$(WIZARD)"

generate-selected-sentences:
	$(PYTHON) -c 'import runpy; runpy.run_path("tools/generate_selected_sentences.py", run_name="__main__")' --wizard "$(WIZARD)" --model "$(PIPER_MODEL)"

generate-units:
	$(PYTHON) -c 'import runpy; runpy.run_path("tools/generate_units.py", run_name="__main__")' --wizard "$(WIZARD)"

generate-human-units:
	$(PYTHON) -c 'import runpy; runpy.run_path("tools/generate_human_units.py", run_name="__main__")' --wizard "$(WIZARD)"

generate-piper-units:
	$(PYTHON) -c 'import runpy; runpy.run_path("tools/generate_piper_units.py", run_name="__main__")' --wizard "$(WIZARD)" --model "$(PIPER_MODEL)"
