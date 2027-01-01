# Independent research cartridge. Run from the top level.
include Makefile
.DEFAULT_GOAL := lab
.PHONY: lab
LABFLAGS = $(FLAGS) -Ilab -ffp-contract=off
LOBJ = build/boot.o build/runtime.o build/divide.o build/optics.o build/desk.o build/solids.o build/klein.o
build/klein.inc: lab/klein.py | build
	python3 -IB lab/klein.py
build/klein.o: build/klein.inc
build/survey.inc: lab/prepare.py lab/scenes.json $(wildcard lab/*.c lab/*.h) | build
	python3 -IB lab/prepare.py
build/optics.o build/desk.o: build/survey.inc
build/desk.o: lab/glyph.inc
$(filter-out build/boot.o build/runtime.o build/divide.o,$(LOBJ)): build/%.o: lab/%.c lab/lab.h | build
	$(CC) $(LABFLAGS) -c $< -o $@
build/benchlab.elf: $(LOBJ) lab/cart.ld
	$(LDARM) --threads=1 -T lab/cart.ld --gc-sections $(LOBJ) -Map=build/lab.map -o $@
build/Beyond.gba: build/benchlab.elf tools/rom.py lab/pack.py
	python3 -IB lab/pack.py $< $@
lab: build/Beyond.gba
build/labgrab: lab/capture.c tests/core.h .local/libmgba.a | build
	$(CC) $(MGBA) -Ilab $< .local/libmgba.a -framework CoreFoundation -o $@
build/panel-test: lab/panel_test.c lab/capture.c tests/core.h .local/libmgba.a | build
	$(CC) $(MGBA) -Ilab $< .local/libmgba.a -framework CoreFoundation -o $@
