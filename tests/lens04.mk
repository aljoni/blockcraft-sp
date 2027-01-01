# Invoke make -f tests/lens04.mk lens04. No personal saves or external BIOS.
include Makefile
D := build/lens04
.PHONY: lens04
lens04: build/art.inc build/boot.o build/runtime.o build/divide.o build/hw.o build/paint.o build/world.o
	mkdir -p $(D)
	$(CC) $(MGBA) tests/lens04_host.c .local/libmgba.a -framework CoreFoundation -o $(D)/observer
	$(CC) $(FLAGS) -DOPENSP_C_DDA -c tests/lens04.c -o $(D)/portable.o
	$(CC) $(FLAGS) -c tests/lens04.c -o $(D)/fast.o
	$(LINK) $(BASE) build/world.o $(D)/portable.o -o $(D)/portable.elf
	$(LINK) $(BASE) build/world.o $(D)/fast.o -o $(D)/fast.elf
	python3 -IB tools/rom.py $(D)/portable.elf $(D)/portable.gba
	python3 -IB tools/rom.py $(D)/fast.elf $(D)/fast.gba
	$(D)/observer $(D)/portable.gba > $(D)/portable.txt
	$(D)/observer $(D)/fast.gba > $(D)/fast.txt
	awk '/^sampled/{print $$4;next}1' $(D)/portable.txt > $(D)/expected.txt
	awk '/^sampled/{print $$4;next}1' $(D)/fast.txt > $(D)/observed.txt
	cmp $(D)/expected.txt $(D)/observed.txt
	cat $(D)/fast.txt

# Optional third leg with the historical tracer in the same test fixture.
.PHONY: lens04-historical
lens04-historical: lens04
	git show world-optics-0.3.0:src/tracer.c > $(D)/historical.c
	sed 's@../src/tracer.c@historical.c@' tests/lens04.c > $(D)/fixture.c
	$(CC) $(FLAGS) -c $(D)/fixture.c -o $(D)/v03.o
	$(LINK) $(BASE) build/world.o $(D)/v03.o -o $(D)/v03.elf
	python3 -IB tools/rom.py $(D)/v03.elf $(D)/v03.gba
	$(D)/observer $(D)/v03.gba > $(D)/v03.txt
	awk '/^sampled/{print $$4;next}1' $(D)/v03.txt > $(D)/ref.txt
	cmp $(D)/ref.txt $(D)/observed.txt
	cat $(D)/v03.txt
