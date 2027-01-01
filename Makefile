.NOTPARALLEL:
CC := clang
LDARM ?= .local/zig-macos-aarch64-0.13.0/zig ld.lld
export ZIG_GLOBAL_CACHE_DIR := $(CURDIR)/.local/zig-cache
export ZIG_LOCAL_CACHE_DIR := $(CURDIR)/.local/zig-cache
export TMPDIR := $(CURDIR)/build
ARM := --target=arm-none-eabi -mcpu=arm7tdmi -mfloat-abi=soft
WARN := -Wall -Wextra -Werror
FLAGS := $(ARM) -ffreestanding -fno-builtin -fstack-usage -fno-unwind-tables -fno-stack-protector -ffunction-sections -fdata-sections -Isrc -Ibuild $(WARN) -O2 -marm
LINK := $(LDARM) --threads=1 -T src/cart.ld --gc-sections
ROM := OpenSP.gba
all: $(ROM)
build:
	mkdir -p build
build/art.inc: tools/art.py | build
	python3 -IB tools/art.py
build/%.o: src/%.c $(wildcard src/*.h) build/art.inc | build
	$(CC) $(FLAGS) $(EXTRA) -c $< -o $@
build/%.o: src/%.s | build
	$(CC) $(ARM) -c $< -o $@
build/divide.o: src/runtime.s | build
	$(CC) $(ARM) -c $< -o $@
BASE = build/boot.o build/hw.o build/paint.o build/runtime.o build/divide.o
OBJ = $(BASE) $(addprefix build/,main.o controls.o world.o audio.o save.o)
OBJ += build/camera.o build/tracer.o build/mods.o build/modmenu.o
build/opensp.elf: $(OBJ) src/cart.ld
	$(LINK) $(OBJ) -o $@ -Map=build/opensp.map
build/empty.gba: build/opensp.elf tools/rom.py
	python3 -IB tools/rom.py --loader $< $@
build/Miami-Nights.ospk: mods/miami-nights/manifest.json mods/miami-nights/palette.json tools/modpack.py | build
	python3 -IB tools/modpack.py compile mods/miami-nights -o $@ --force
$(ROM): build/empty.gba build/Miami-Nights.ospk tools/modpack.py
	python3 -IB tools/modpack.py repack $< build/Miami-Nights.ospk -o $@ --force
	python3 -IB tools/rom.py $@
milestones/01-Cube.gba: $(BASE) build/cube.o src/cart.ld tools/rom.py
	$(LINK) $(BASE) build/cube.o -o build/cube.elf
	python3 -IB tools/rom.py build/cube.elf $@
TEST_REST_US ?= 7500
MGBA=-DOPENSP_TEST_REST_US=$(TEST_REST_US) -O2 -Isrc -I.local/mgba-0.10.5/include -DMINIMAL_CORE=1 -DDISABLE_THREADING -DM_CORE_GBA -DBUILD_STATIC
build/play: tests/play.c tests/core.h .local/libmgba.a | build
	$(CC) $(MGBA) $< .local/libmgba.a -framework CoreFoundation -o $@
milestones/02-Traversal.gba: $(BASE) build/bench.o build/world.o src/cart.ld tools/rom.py
	$(LINK) $(BASE) build/bench.o build/world.o -o build/bench.elf
	python3 -IB tools/rom.py build/bench.elf $@
SAN=-Wall -Wextra -Werror -std=c11 -O2 -Isrc -Ibuild -fsanitize=undefined,bounds -fno-sanitize-recover=all
test: build/art.inc
	$(CC) $(SAN) tests/playfield.c src/controls.c src/paint.c src/world.c -o build/playfield
	build/playfield
	$(CC) $(SAN) tests/world.c src/world.c -o build/world-check
	build/world-check
	$(CC) $(SAN) tests/save.c -o build/check-save
	build/check-save
build/suite: tests/suite.c tests/core.h .local/libmgba.a | build
	$(CC) $(MGBA) $< .local/libmgba.a -framework CoreFoundation -o $@
optics: build/art.inc
	$(CC) $(SAN) tests/tracer.c src/tracer.c src/world.c -o build/tracer-check
	build/tracer-check
build/tour: tests/tour.c tests/suite.c tests/core.h .local/libmgba.a | build
	$(CC) $(MGBA) $< .local/libmgba.a -framework CoreFoundation -o $@
build/shelter: tests/shelter.c tests/suite.c tests/core.h src/save.c .local/libmgba.a | build
	$(CC) $(MGBA) $< .local/libmgba.a -framework CoreFoundation -o $@
movie: all build/tour
	mkdir -p media
	python3 -IB tools/movie.py
example: all build/shelter
	build/shelter >reports/Shelter.txt
	python3 -IB tools/png.py shelter shelter-focus shelter-print
check:
	sh tools/check.sh
exposures: all build/suite
	sh tools/test-lens.sh 0 1 2 3 4
.PHONY: test optics movie example check exposures all

build/mod-play: tests/mod_play.c tests/suite.c tests/core.h build/art.inc .local/libmgba.a
	$(CC) $(MGBA) -Ibuild $< .local/libmgba.a -framework CoreFoundation -o $@
mod-test: all
	$(CC) $(SAN) -fsanitize=address tests/mod_registry.c src/mods.c -o build/mod-registry
	build/mod-registry
	python3 -IB tests/mod_tool.py
mod-check: mod-test build/mod-play
	sh tools/mod-check.sh
.PHONY: mod-test mod-check
