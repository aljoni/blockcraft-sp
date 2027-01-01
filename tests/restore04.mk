# Invoke from the project root. No SRAM files, snapshots or host writes to emulated RAM.
include Makefile
.PHONY: restore04
restore04: build/art.inc build/boot.o build/runtime.o build/divide.o
	$(CC) $(SAN) -fsanitize=address tests/restore04.c src/controls.c src/world.c src/paint.c -o build/restore04-native
	build/restore04-native >build/restore04-native.txt
	$(CC) $(FLAGS) -c tests/restore04.c -o build/restore04.o
	$(CC) $(FLAGS) -c src/controls.c -o build/restore04-input.o
	$(CC) $(FLAGS) -c src/world.c -o build/restore04-world.o
	$(LINK) build/boot.o build/restore04.o build/restore04-input.o build/restore04-world.o build/runtime.o build/divide.o -o build/restore04.elf
	python3 -IB tools/rom.py build/restore04.elf build/restore04.gba
	$(CC) $(MGBA) tests/restore04_play.c .local/libmgba.a -framework CoreFoundation -o build/restore04-play
	build/restore04-play >build/restore04-gba.txt
	cmp build/restore04-native.txt build/restore04-gba.txt
	cat build/restore04-gba.txt
