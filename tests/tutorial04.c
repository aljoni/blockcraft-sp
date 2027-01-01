// Headless tutorial check. Drive only the controller and observe the display bus.
// Never load a save file or export an image.
#define main originalSuite
#include "suite.c"
#undef main

static void grass(int frozen) {
    unsigned io = g->busRead16(g, 0x04000000);
    assert((io & 7) == 4 && probe(21) == 1);
    unsigned page = 0x06000000 + ((io & 16) ? 0xa000 : 0);
    unsigned n = 0;
    // The background material table starts at 16 with 12 slots per material.
    // Check that some actual full-resolution world pixels use grass (ID 1).
    for (int i = 0; i < 240 * 120; ++i) {
        unsigned index = g->busRead8(g, page + i);
        if (index >= 28 && index < 40) n++;
    }
    assert(n > 0);
    unsigned ice = 0;
    for (int index = 28; index < 40; ++index)
        ice += g->busRead16(g, 0x05000000 + index * 2) == 0x7fe0;
    assert(ice == (frozen ? 12u : 0u));
    printf("Grass pixels %u, cyan shades %u, player edits %u\n", n, ice, probe(18));
}

int main(int argc, char **argv) {
    assert(argc == 2);
    memset(ram, 255, sizeof ram);
    rom = argv[1];
    opening();
    assert(!probe(40) && !probe(41) && probe(45) == 1);
    begin(START);
    assert(probe(14) && !probe(46));
    menu(0); tap(UP); tap(A); until(10, 160);
    run(0, 5); tap(RIGHT); run(0, 5);
    assert(probe(43) == 1);
    tap(A); run(0, 8);
    assert(probe(46) == 1);
    tap(B); until(2, 40); tap(B); until(5, 60);
    run(0, 85);
    run(R | DOWN, 60); run(0, 100);
    assert(probe(19) == 8 && !probe(18) && !probe(47));
    grass(0);
    tap(A); run(0, 140);
    assert(probe(18) == 1 && probe(47) == 1);
    grass(1);
    tap(B); run(0, 140);
    assert(!probe(18) && !probe(47) && !probe(54) && !probe(55) && !probe(58));
    grass(0);
    closeCore();
    for (unsigned i = 0; i < sizeof ram; ++i) assert(ram[i] == 255);
    puts("PASS Frost placed, removed, palette restored and synthetic SRAM unchanged");
    return 0;
}
