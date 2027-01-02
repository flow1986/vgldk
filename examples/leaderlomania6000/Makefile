OUT = out
ROOT = ../..
PYTHON ?= python3
LEGACY = dev_process/sources

.PHONY: all cart check stack-cart stack-check game-cart game-check ui-cart ui-check speech-cart speech-check play-cart play-check play-balance ram-diag-cart ram-diag-check web-build web-check window-cart window-check
all: cart

$(OUT):
	mkdir -p $(OUT)

$(OUT)/crt0.rel: ../27c512_test_cart/crt0.s | $(OUT)
	sdasz80 -o $@ $<

$(OUT)/stack_crt0.rel: $(LEGACY)/stack_crt0.s | $(OUT)
	sdasz80 -o $@ $<

$(OUT)/game.rel: $(LEGACY)/game.c $(LEGACY)/game.h | $(OUT)
	sdcc -mz80 --std-c99 --opt-code-size -c -o $@ $<

$(OUT)/ui_model.rel: $(LEGACY)/ui_model.c $(LEGACY)/ui_model.h | $(OUT)
	sdcc -mz80 --std-c99 --opt-code-size -c -o $@ $<

$(OUT)/leaderlomania-ui.ihx: $(LEGACY)/ui_cart.c $(LEGACY)/ui_model.h $(OUT)/stack_crt0.rel $(OUT)/ui_model.rel $(ROOT)/include/arch/gl6000sl/lcd.h $(ROOT)/include/arch/gl6000sl/keyboard.h $(ROOT)/include/arch/gl6000sl/system.h
	sdcc -mz80 --std-c99 --opt-code-size --no-std-crt0 --code-loc 0x8020 --data-loc 0xc000 \
		-DVGLDK_SERIES=6000 -I$(ROOT)/include -o $@ $(OUT)/stack_crt0.rel $< $(OUT)/ui_model.rel

$(OUT)/leaderlomania.ihx: $(LEGACY)/leaderlomania.c ../../chat-sicherung/tts_units_custom_cut_20261227.h $(OUT)/crt0.rel $(ROOT)/include/arch/gl6000sl/lcd.h $(ROOT)/include/arch/gl6000sl/keyboard.h $(ROOT)/include/arch/gl6000sl/system.h
	sdcc -mz80 --std-c99 --opt-code-size --no-std-crt0 --code-loc 0x8020 --data-loc 0xc000 \
		-DVGLDK_SERIES=6000 -I$(ROOT)/include -o $@ $(OUT)/crt0.rel $<

$(OUT)/leaderlomania-stack.ihx: $(LEGACY)/leaderlomania.c ../../chat-sicherung/tts_units_custom_cut_20261227.h $(OUT)/stack_crt0.rel $(ROOT)/include/arch/gl6000sl/lcd.h $(ROOT)/include/arch/gl6000sl/keyboard.h $(ROOT)/include/arch/gl6000sl/system.h
	sdcc -mz80 --std-c99 --opt-code-size --no-std-crt0 --code-loc 0x8020 --data-loc 0xc000 \
		-DVGLDK_SERIES=6000 -DSTACK_DIAG -I$(ROOT)/include -o $@ $(OUT)/stack_crt0.rel $<

$(OUT)/leaderlomania-game.ihx: $(LEGACY)/leaderlomania.c $(LEGACY)/game.h ../../chat-sicherung/tts_units_custom_cut_20261227.h $(OUT)/stack_crt0.rel $(OUT)/game.rel $(ROOT)/include/arch/gl6000sl/lcd.h $(ROOT)/include/arch/gl6000sl/keyboard.h $(ROOT)/include/arch/gl6000sl/system.h
	sdcc -mz80 --std-c99 --opt-code-size --no-std-crt0 --code-loc 0x8020 --data-loc 0xc000 \
		-DVGLDK_SERIES=6000 -DPLAYABLE -DSTACK_DIAG -I$(ROOT)/include -o $@ $(OUT)/stack_crt0.rel $< $(OUT)/game.rel

check: $(OUT)/leaderlomania.ihx
	$(PYTHON) tests/test_cart.py $(OUT)/leaderlomania.ihx $(OUT)/leaderlomania.map

cart: check
	$(PYTHON) build_image.py $(OUT)/leaderlomania.ihx

stack-check: $(OUT)/leaderlomania-stack.ihx
	$(PYTHON) tests/test_stack.py $(OUT)/leaderlomania-stack.ihx $(OUT)/leaderlomania-stack.map
	$(PYTHON) tests/test_cart.py $(OUT)/leaderlomania-stack.ihx $(OUT)/leaderlomania-stack.map

stack-cart: stack-check
	$(PYTHON) build_image.py $(OUT)/leaderlomania-stack.ihx stack

game-check: $(OUT)/leaderlomania-game.ihx
	cc -std=c99 -Wall -Wextra -Werror $(LEGACY)/game.c tests/test_game.c -o $(OUT)/game-rules-test
	$(OUT)/game-rules-test
	$(PYTHON) tests/test_game_cart.py $(OUT)/leaderlomania-game.ihx $(OUT)/leaderlomania-game.map
	$(PYTHON) tests/test_stack.py $(OUT)/leaderlomania-game.ihx $(OUT)/leaderlomania-game.map

game-cart: game-check
	$(PYTHON) build_image.py $(OUT)/leaderlomania-game.ihx game

ui-check: $(OUT)/leaderlomania-ui.ihx
	cc -std=c99 -Wall -Wextra -Werror $(LEGACY)/ui_model.c tests/test_ui_model.c -o $(OUT)/ui-model-test
	$(OUT)/ui-model-test
	$(PYTHON) tests/test_ui_cart.py $(OUT)/leaderlomania-ui.ihx $(OUT)/leaderlomania-ui.map

ui-cart: ui-check
	$(PYTHON) build_image.py $(OUT)/leaderlomania-ui.ihx ui

$(OUT)/speech_bank.rel: $(LEGACY)/speech_bank.s | $(OUT)
	sdasz80 -o $@ $<

$(OUT)/leaderlomania-speech.ihx: $(LEGACY)/speech_cart.c $(OUT)/crt0.rel $(OUT)/speech_bank.rel $(ROOT)/include/arch/gl6000sl/lcd.h $(ROOT)/include/arch/gl6000sl/keyboard.h $(ROOT)/include/arch/gl6000sl/system.h
	sdcc -mz80 --std-c99 --opt-code-size --no-std-crt0 --code-loc 0x8020 --data-loc 0xc000 \
		-DVGLDK_SERIES=6000 -I$(ROOT)/include -o $@ $(OUT)/crt0.rel $< $(OUT)/speech_bank.rel

speech-check: $(OUT)/leaderlomania-speech.ihx speech_samples.h
	$(PYTHON) tests/test_speech_cart.py $(OUT)/leaderlomania-speech.ihx

speech-cart: speech-check
	$(PYTHON) build_speech_image.py $(OUT)/leaderlomania-speech.ihx

WINDOW = $(OUT)/window
WINDOW_CFLAGS = -mz80 --std-c99 --opt-code-size -DVGLDK_SERIES=6000 -I$(ROOT)/include
WINDOW_RELS = $(WINDOW)/crt0.rel $(WINDOW)/main.rel $(WINDOW)/bank.rel \
	$(WINDOW)/bank1.rel $(WINDOW)/bank2.rel $(WINDOW)/bank3.rel

$(WINDOW):
	mkdir -p $(WINDOW)

$(WINDOW)/%.rel: $(LEGACY)/window/%.c $(LEGACY)/window/window.h | $(WINDOW)
	sdcc $(WINDOW_CFLAGS) -c -o $@ $<

$(WINDOW)/crt0.rel: $(LEGACY)/window/crt0.s | $(WINDOW)
	sdasz80 -o $@ $<

$(WINDOW)/bank.rel: play/bank.s | $(WINDOW)
	sdasz80 -o $@ $<

$(OUT)/leaderlomania-window.ihx: $(WINDOW_RELS)
	sdcc -mz80 --no-std-crt0 --code-loc 0x4100 --data-loc 0xc000 \
		-Wl-b_CODE_1=0x18000 -Wl-b_CODE_2=0x28000 -Wl-b_CODE_3=0x38000 \
		-o $@ $(WINDOW_RELS)

window-check: $(OUT)/leaderlomania-window.ihx speech_samples.h
	$(PYTHON) tests/test_window_cart.py $(OUT)/leaderlomania-window.ihx

window-cart: window-check
	$(PYTHON) build_window_image.py $(OUT)/leaderlomania-window.ihx

PLAY = $(OUT)/play
# the high allocation limit saves about 2.7 KiB; build with make -j
PLAY_CFLAGS = -mz80 --std-c99 --opt-code-size --max-allocs-per-node 50000 \
	-DVGLDK_SERIES=6000 -I$(ROOT)/include
PLAY_RELS = $(PLAY)/crt0.rel $(PLAY)/main.rel $(PLAY)/bank.rel $(PLAY)/tables.rel \
	$(PLAY)/ui.rel $(PLAY)/draw.rel $(PLAY)/rules.rel $(PLAY)/ai.rel \
	$(PLAY)/combat.rel $(PLAY)/alliance.rel $(PLAY)/menu.rel $(PLAY)/island.rel \
	$(PLAY)/place.rel

$(PLAY):
	mkdir -p $(PLAY)

$(PLAY)/%.rel: play/%.c play/lm.h play/ui.h | $(PLAY)
	sdcc $(PLAY_CFLAGS) -c -o $@ $<

$(PLAY)/menu.rel: play/campaign.h

$(PLAY)/crt0.rel: play/crt0.s | $(PLAY)
	sdasz80 -o $@ $<

$(PLAY)/bank.rel: play/bank.s | $(PLAY)
	sdasz80 -o $@ $<

# common code in the window at 0x4000, banks 1..3 at 0x8000; the addresses
# must match build_play_image.py
$(OUT)/leaderlomania-play.ihx: $(PLAY_RELS)
	sdcc -mz80 --no-std-crt0 --code-loc 0x4100 --data-loc 0xc000 \
		-Wl-b_CODE_1=0x18000 -Wl-b_CODE_2=0x28000 -Wl-b_CODE_3=0x38000 \
		-o $@ $(PLAY_RELS)

play-check: $(OUT)/leaderlomania-play.ihx speech_samples.h
	cc -std=c99 -Wall -Wextra -Werror play/rules.c play/combat.c play/alliance.c play/tables.c play/ai.c tests/test_play_rules.c -o $(PLAY)/rules-test
	$(PLAY)/rules-test
	$(PYTHON) tests/test_play_cart.py $(OUT)/leaderlomania-play.ihx

play-balance: | $(PLAY)
	cc -std=c99 -O2 play/rules.c play/combat.c play/alliance.c play/tables.c play/ai.c tests/sim_campaign.c -o $(PLAY)/balance
	$(PLAY)/balance

play-cart: play-check
	$(PYTHON) build_play_image.py $(OUT)/leaderlomania-play.ihx

RAM_DIAG = $(OUT)/ram-diag
RAM_DIAG_RELS = $(filter-out $(PLAY)/main.rel,$(PLAY_RELS)) $(RAM_DIAG)/main.rel $(RAM_DIAG)/ram_diag.rel

$(RAM_DIAG):
	mkdir -p $(RAM_DIAG)

$(RAM_DIAG)/main.rel: play/main.c play/lm.h play/ui.h | $(RAM_DIAG)
	sdcc $(PLAY_CFLAGS) -DRAM_DIAG -c -o $@ $<

$(RAM_DIAG)/ram_diag.rel: play/ram_diag.c play/lm.h play/ui.h | $(RAM_DIAG)
	sdcc $(PLAY_CFLAGS) -c -o $@ $<

$(OUT)/leaderlomania-ram-diag.ihx: $(RAM_DIAG_RELS)
	sdcc -mz80 --no-std-crt0 --code-loc 0x4100 --data-loc 0xc000 \
		-Wl-b_CODE_1=0x18000 -Wl-b_CODE_2=0x28000 -Wl-b_CODE_3=0x38000 \
		-o $@ $(RAM_DIAG_RELS)

ram-diag-check: $(OUT)/leaderlomania-ram-diag.ihx speech_samples.h
	$(PYTHON) tests/test_ram_diag.py $(OUT)/leaderlomania-ram-diag.ihx

ram-diag-cart: ram-diag-check
	$(PYTHON) build_ram_diag_image.py $(OUT)/leaderlomania-ram-diag.ihx

WEB_SOURCES = web/runtime.c play/tables.c play/ui.c play/draw.c play/rules.c \
	play/ai.c play/combat.c play/alliance.c play/menu.c play/island.c play/place.c
WEB_AUDIO = $(addprefix web/audio/,00.wav 01.wav 02.wav 03.wav 04.wav 05.wav \
	06.wav 07.wav 08.wav 09.wav 10.wav 11.wav 12.wav 13.wav 14.wav 15.wav \
	16.wav 17.wav 18.wav 19.wav 20.wav 21.wav 22.wav)

web/game.js: $(WEB_SOURCES) play/lm.h play/ui.h play/campaign.h $(ROOT)/include/arch/gl6000sl/font-4x6.c
	emcc -O2 -sASYNCIFY=1 -sASYNCIFY_STACK_SIZE=65536 -sSINGLE_FILE=1 \
		-sENVIRONMENT=web -o $@ $(WEB_SOURCES)

web/leaderlomania.html: web/index.html web/style.css web/browser.js web/game.js web/bundle.py $(WEB_AUDIO)
	$(PYTHON) web/bundle.py

web-build: web/leaderlomania.html

$(OUT)/web-test/game.js: $(WEB_SOURCES) tests/web_test_hooks.c play/lm.h play/ui.h play/campaign.h $(ROOT)/include/arch/gl6000sl/font-4x6.c | $(OUT)
	mkdir -p $(OUT)/web-test
	emcc -O2 -DWEB_TEST -sASYNCIFY=1 -sASYNCIFY_STACK_SIZE=65536 -sSINGLE_FILE=1 \
		-sENVIRONMENT=web -o $@ $(WEB_SOURCES) tests/web_test_hooks.c

web-check: web-build $(OUT)/web-test/game.js
	$(PYTHON) tests/test_web.py
