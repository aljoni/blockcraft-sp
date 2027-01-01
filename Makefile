.NOTPARALLEL:
CC := clang
LDARM ?= .local/zig-macos-aarch64-0.13.0/zig ld.lld
export ZIG_GLOBAL_CACHE_DIR := $(CURDIR)/.local/zig-cache
export ZIG_LOCAL_CACHE_DIR := $(CURDIR)/.local/zig-cache
export TMPDIR := $(CURDIR)/build
ARM := --target=arm-none-eabi -mcpu=arm7tdmi -mfloat-abi=soft
WARN := -Wall -Wextra -Werror
FLAGS := -DOPENSP_LANDS $(ARM) -ffreestanding -fno-builtin -fstack-usage -fno-unwind-tables -fno-stack-protector -ffunction-sections -fdata-sections -Isrc -Ibuild $(WARN) -O2 -marm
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
OBJ += build/camera.o build/tracer.o build/mods.o build/modmenu.o build/vm.o build/cinema.o
build/opensp.elf: $(OBJ) src/cart.ld
	$(LINK) $(OBJ) -o $@ -Map=build/opensp.map
build/empty.gba: build/opensp.elf tools/rom.py
	python3 -IB tools/rom.py --loader $< $@
build/Miami-Nights.ospk: mods/miami-nights/manifest.json mods/miami-nights/palette.json tools/modpack.py | build
	python3 -IB tools/modpack.py compile mods/miami-nights -o $@ --force
SCRIPT_TOOLS = tools/ospc.py tools/bytecode.py tools/modpack.py
build/Pulse.ospk: mods/pulse/init.lua mods/pulse/manifest.json $(SCRIPT_TOOLS) | build
	python3 -IB tools/ospc.py compile mods/pulse -o $@ --force
build/Signal.ospk: mods/signal/init.lua mods/signal/manifest.json $(SCRIPT_TOOLS) | build
	python3 -IB tools/ospc.py compile mods/signal -o $@ --force
OLD_PACKS = build/Miami-Nights.ospk build/Pulse.ospk build/Signal.ospk
PACKS = $(OLD_PACKS) build/Living-Lights.ospk build/Architect.ospk build/Terraform.ospk build/Tides.ospk build/Alpine.ospk build/Archipelago.ospk build/Afterglow.ospk
build/Afterglow.ospk: $(wildcard mods/afterglow/*) tools/modpack.py | build
	python3 -IB tools/modpack.py compile mods/afterglow -o $@ --force
build/compat.gba: build/empty.gba $(OLD_PACKS) tools/modpack.py
	python3 -IB tools/modpack.py repack $< $(OLD_PACKS) -o $@ --force
build/Alpine.ospk: $(wildcard mods/alpine/*) tools/terrain.py | build
	python3 -IB tools/terrain.py compile mods/alpine -o $@ --force
build/Archipelago.ospk: $(wildcard mods/archipelago/*) tools/terrain.py | build
	python3 -IB tools/terrain.py compile mods/archipelago -o $@ --force
define SCRIPT_RULE
build/$(1).ospk: $$(wildcard mods/$(2)/*) $$(SCRIPT_TOOLS) | build
	python3 -IB tools/ospc.py compile mods/$(2) -o $$@ --force
endef
$(eval $(call SCRIPT_RULE,Living-Lights,living-lights))
$(eval $(call SCRIPT_RULE,Architect,architect))
$(eval $(call SCRIPT_RULE,Terraform,terraform))
$(eval $(call SCRIPT_RULE,Tides,tides))
$(ROM): build/empty.gba $(PACKS) $(SCRIPT_TOOLS)
	python3 -IB tools/modpack.py repack $< $(PACKS) -o $@ --force
	python3 -IB tools/rom.py $@
build/palette.gba: build/empty.gba build/Miami-Nights.ospk tools/modpack.py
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
mod-test: all build/palette.gba
	$(CC) $(SAN) -fsanitize=address tests/mod_registry.c src/mods.c src/vm.c -o build/mod-registry
	build/mod-registry
	python3 -IB tests/mod_tool.py
mod-check: mod-test build/mod-play
	sh tools/mod-check.sh
.PHONY: mod-test mod-check

build/vmtrace: tests/vmtrace.c src/vm.c src/mods.c src/vm.h src/mods.h | build
	$(CC) $(SAN) -fsanitize=address tests/vmtrace.c src/mods.c src/vm.c -o $@
build/script-play: tests/script_play.c tests/suite.c tests/core.h build/art.inc .local/libmgba.a
	$(CC) $(MGBA) -Ibuild $< .local/libmgba.a -framework CoreFoundation -o $@
script-test: all build/vmtrace
	mkdir -p build/hostile
	python3 -IB tests/compiler.py
	python3 -IB tests/script_cases.py
	$(CC) $(SAN) -fsanitize=address tests/script_registry.c src/mods.c src/vm.c -o build/hostile/registry
	python3 -IB tests/script_banks.py build/hostile/registry
	$(CC) $(SAN) -fsanitize=address tests/scheduler.c src/mods.c src/vm.c -o build/scheduler
	build/scheduler
	python3 -IB tests/reference_vm.py
.PHONY: script-test

script-check: build/compat.gba script-test build/script-play
	mkdir -p gallery/script build/script
	build/script-play fixtures >reports/ScriptBanks.txt
	build/script-play >reports/ScriptPairs.txt
	build/script-play film >reports/ScriptDemo.txt
	python3 -IB tools/png.py $(addprefix script/,pulse-off pulse-on signal bridge pink flare base lit photo)
	sh tools/script-film.sh >reports/Film.txt
.PHONY: script-check
build/legacy: tests/legacy.c tests/suite.c tests/core.h .local/libmgba.a | build
	$(CC) $(MGBA) $< .local/libmgba.a -framework CoreFoundation -o $@
LOADER_ROM ?= .local/loader-release/OpenSP-ModLoader-0.1.0.gba
legacy-check: all build/legacy
	test "$$(shasum -a 256 "$(LOADER_ROM)" | cut -c1-64)" = "$$(head -1 reports/loader/Release.sha256 | cut -c1-64)"
	build/legacy "$(LOADER_ROM)" >reports/ScriptSave.txt
.PHONY: legacy-check

build/world-play: tests/world_play.c tests/core.h tests/suite.c .local/libmgba.a | build
	$(CC) $(MGBA) $< .local/libmgba.a -framework CoreFoundation -o $@
world-play: all build/world-play build/compat.gba
	mkdir -p gallery/world build/world
	build/world-play > reports/World.txt
	python3 -IB tools/png.py $(addprefix world/,estuary alpine ridge archipelago reef rack aim base posts lintel arch dusk night missing ebb flood lens afterglow)
	sh tools/world-film.sh >reports/WorldFilm.txt
.PHONY: world-play

build/weights: tests/weights.c tests/shelter.c tests/suite.c tests/core.h .local/libmgba.a | build
	$(CC) $(MGBA) $< .local/libmgba.a -framework CoreFoundation -o $@
build/views: tests/views.c tests/world_play.c tests/suite.c tests/core.h .local/libmgba.a | build
	$(CC) $(MGBA) $< .local/libmgba.a -framework CoreFoundation -o $@
weight-check: all build/weights
	python3 -IB tests/weights.py >reports/Weights.txt
	build/weights >>reports/Weights.txt
world-photos: all build/views
	mkdir -p gallery/world build/world
	build/views > reports/Tripods.txt
	python3 -IB tools/png.py $(addprefix world/,summit summit-range atoll atoll-range portico portico-range)
world-test: all
	mkdir -p build/landlab
	python3 -IB tests/world_vm.py
	$(CC) $(SAN) -fsanitize=address tests/terrain_save.c -o build/terrain-save
	build/terrain-save
	python3 -IB tests/terrain/verify.py
.PHONY: world-test world-photos weight-check

SCRIPT_ROM ?= .local/baseline.gba
baseline-check: all build/legacy
	test "$$(shasum -a 256 "$(SCRIPT_ROM)" | cut -c1-64)" = "$$(head -1 reports/v02/SHA256SUMS | cut -c1-64)"
	build/legacy "$(SCRIPT_ROM)" >reports/PreviousSave.txt
.PHONY: baseline-check

build/replay: tests/replay.c tests/core.h .local/libmgba.a | build
	$(CC) $(MGBA) $< .local/libmgba.a -framework CoreFoundation -o $@
replay: all build/replay
	build/replay OpenSP.gba reports/World.events
.PHONY: replay

$(eval $(call SCRIPT_RULE,Span,span))
$(eval $(call SCRIPT_RULE,Hamlet,hamlet))
build/capture: tests/capture.c tests/core.h .local/libmgba.a | build
	$(CC) $(MGBA) $< .local/libmgba.a -framework CoreFoundation -o $@
SEQUENCE = cinema/awakens.json tools/cinema.py build/Span.ospk build/Hamlet.ospk
build/scout.gba: all $(SEQUENCE)
	python3 -IB tools/cinema.py compile cinema/awakens.json --rom OpenSP.gba -o $@ --scout
OpenSP-Cinema.gba: OpenSP.gba $(SEQUENCE) cinema/ticks.bin cinema/proofs.json
	python3 -IB tools/cinema.py compile cinema/awakens.json --rom OpenSP.gba -o $@ --ticks cinema/ticks.bin --proofs cinema/proofs.json --pack build/A-World-Awakens.oscn
	python3 -IB tools/rom.py $@
cinema: OpenSP-Cinema.gba
.PHONY: cinema
build/slate: tools/slate.c | build
	$(CC) -O2 $< -framework CoreGraphics -framework CoreText -framework CoreFoundation -o $@
build/checkpoint04: tests/checkpoint04.c tests/capture.c tests/core.h .local/libmgba.a | build
	$(CC) $(MGBA) $< .local/libmgba.a -framework CoreFoundation -o $@
