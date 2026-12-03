CC = gcc
SDCC = sdcc
OUT = out

.PHONY: check check-bank check-port check-layout image page1 page2
check: $(OUT)/sprites_test $(OUT)/sprites.rel $(OUT)/bank.ihx
	$(OUT)/sprites_test

check-bank: $(OUT)/bank.ihx
	python3 tests/bank_test.py $(OUT)/bank.ihx $(OUT)/bank.map

check-port: image
	python3 tests/port_test.py $(OUT)/page1.ihx $(OUT)/page1.map $(OUT)/page2.ihx $(OUT)/page2.map $(OUT)/ebasic6000-onerom-32k.bin

check-layout: $(OUT)/page1.ihx $(OUT)/page2.ihx
	python3 tests/check_layout.py $(OUT)
	python3 tests/layout_test.py

page1: $(OUT)/page1.ihx

page2: $(OUT)/page2.ihx

image: $(OUT)/ebasic6000-onerom-32k.bin

$(OUT):
	mkdir -p $(OUT)

$(OUT)/sprites_test: sprites.c sprites.h tests/sprites_test.c | $(OUT)
	$(CC) -std=c99 -Wall -Wextra -Werror -pedantic sprites.c tests/sprites_test.c -o $@

$(OUT)/sprites.rel: sprites.c sprites.h | $(OUT)
	$(SDCC) -mz80 --std-c99 -c sprites.c -o $@

$(OUT)/bank.rel: bank.s | $(OUT)
	sdasz80 -l -o $@ $<

$(OUT)/bank.ihx: $(OUT)/bank.rel Makefile
	sdldz80 -n -m -w -i $@ -b BANK=0x8000 $<

$(OUT)/port1.rel: port1.s | $(OUT)
	sdasz80 -l -o $@ $<

$(OUT)/MAIN.s: upstream/bbcz80/MAIN.Z80 upstream/m80_to_sdas.py Makefile | $(OUT)
	sed -e "s/^VERMSG:	DEFM	'BBC BASIC (Z80) Version 5.00  '/VERMSG:	DEFM	'eBASIC6000'/" \
	    -e "s/^NOTICE:	DEFM	'(C) Copyright R.T.Russell 2025'/NOTICE:	DEFM	'Santiago Crespo; R.T. Russell'/" $< > $(OUT)/MAIN.Z80
	grep -q "'eBASIC6000'" $(OUT)/MAIN.Z80
	grep -q "'Santiago Crespo; R.T. Russell'" $(OUT)/MAIN.Z80
	python3 upstream/m80_to_sdas.py $(OUT)/MAIN.Z80 $@ CODE

$(OUT)/%.s: upstream/bbcz80/%.Z80 upstream/m80_to_sdas.py | $(OUT)
	python3 upstream/m80_to_sdas.py $< $@ $(if $(filter DATA,$*),RAM,CODE)

$(OUT)/%.rel: $(OUT)/%.s
	sdasz80 -l -o $@ $<

$(OUT)/page1.ihx: $(OUT)/port1.rel $(OUT)/MAIN.rel $(OUT)/EXEC.rel $(OUT)/EVAL.rel $(OUT)/MATH.rel $(OUT)/DATA.rel $(OUT)/bank.rel Makefile
	sdldz80 -n -m -w -i $@ -b CODE=0x8000 -b BANK=0xBF00 -b RAM=0xC000 $(filter %.rel,$^)

$(OUT)/port2.rel: port2.s | $(OUT)
	sdasz80 -g -l -o $@ $<

$(OUT)/platform.rel: platform.c sprites.h ../include/arch/gl6000sl/lcd.h ../include/arch/gl6000sl/keyboard.h | $(OUT)
	$(SDCC) -mz80 --std-c99 --opt-code-size --codeseg P2 --constseg P2 --dataseg PLATFORM -I../include -c $< -o $@

$(OUT)/sprites_p2.rel: sprites.c sprites.h | $(OUT)
	$(SDCC) -mz80 --std-c99 --opt-code-size --codeseg P2 --constseg P2 --dataseg PLATFORM -c $< -o $@

$(OUT)/ASMB.s: upstream/bbcz80/ASMB.Z80 upstream/m80_to_sdas.py | $(OUT)
	python3 upstream/m80_to_sdas.py $< $@ P2

$(OUT)/p1calls.s: $(OUT)/page1.ihx upstream/mksyms.py
	python3 upstream/mksyms.py $(OUT)/page1.map $@ --addr R_CALL1 bank_jump1 not_implemented bad_command bad_parameter ESCAPE LISTON COUNT ACCS OC PC --call TABIT CRLF OUT VAR ZERO STOREN ERROR EXPRI EXPRS

$(OUT)/p1calls.rel: $(OUT)/p1calls.s
	sdasz80 -g -l -o $@ $<

$(OUT)/page2.ihx: $(OUT)/port2.rel $(OUT)/platform.rel $(OUT)/sprites_p2.rel $(OUT)/ASMB.rel $(OUT)/p1calls.rel Makefile
	sdldz80 -n -m -w -i $@ -b P2=0x8000 -b _P2=0x9000 -b _CODE=0xB000 -b _PLATFORM=0xD000 -k /usr/share/sdcc/lib/z80 -l z80 $(filter %.rel,$^)

$(OUT)/ebasic6000-onerom-32k.bin: $(OUT)/page1.ihx $(OUT)/page2.ihx upstream/mkcart.py check-layout
	python3 upstream/mkcart.py $(OUT)/page1.ihx $(OUT)/page2.ihx $@
