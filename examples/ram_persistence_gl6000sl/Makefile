OUT = out
ROOT = ../..

ARDUINO_CLI ?= arduino-cli

.PHONY: all check cart firmware
all: cart

$(OUT):
	mkdir -p $(OUT)

$(OUT)/crt0.rel: ../27c512_test_cart/crt0.s | $(OUT)
	sdasz80 -o $@ $<

$(OUT)/retention_fill.rel: retention_fill.s | $(OUT)
	sdasz80 -o $@ $<

$(OUT)/esp_core_test: esp_ram_persistence/tests/core_test.cpp esp_ram_persistence/core.h | $(OUT)
	g++ -std=c++11 -Wall -Wextra -Werror -pedantic -o $@ $<

$(OUT)/esp_lifecycle_test: esp_ram_persistence/tests/lifecycle_test.cpp esp_ram_persistence/esp_ram_persistence.ino esp_ram_persistence/core.h $(wildcard esp_ram_persistence/tests/mocks/*.h) | $(OUT)
	g++ -std=c++11 -Wall -Wextra -Werror -pedantic -Iesp_ram_persistence/tests/mocks -o $@ $<

$(OUT)/cart.ihx: cart.c $(OUT)/crt0.rel $(OUT)/retention_fill.rel $(ROOT)/include/arch/gl6000sl/system.h $(ROOT)/include/arch/gl6000sl/lcd.h $(ROOT)/include/arch/gl6000sl/keyboard.h $(ROOT)/include/arch/gl6000sl/softserial.h
	sdcc -mz80 --std-c99 --opt-code-size --no-std-crt0 --code-loc 0x8020 --data-loc 0xc000 \
		-DVGLDK_SERIES=6000 -I$(ROOT)/include -o $@ $(OUT)/crt0.rel $(OUT)/retention_fill.rel cart.c

check: $(OUT)/cart.ihx $(OUT)/esp_core_test $(OUT)/esp_lifecycle_test
	python3 tests/test_cart.py $(OUT)/cart.ihx $(OUT)/cart.map
	$(OUT)/esp_core_test
	$(OUT)/esp_lifecycle_test

cart: check
	python3 build_cart.py $(OUT)/cart.ihx

firmware: check
	python3 build_esp.py --arduino-cli "$(ARDUINO_CLI)"
