// OpenSP content API 1. Storage owns immutable, word-aligned memory for the session.
#pragma once
#include <stdint.h>
#include <stddef.h>

enum {
    MOD_SLOTS = 10, MOD_SLOT_BYTES = 65536, MOD_HEADER = 128,
    MOD_FRAMES = 16, MOD_VERSION = 20, MOD_ID = 24, MOD_NAME = 56, MOD_AUTHOR = 88,
    MOD_FIRST = 16, MOD_COLORS = 256 - MOD_FIRST
};
typedef struct {
    const uint8_t *packs[MOD_SLOTS];
    const uint8_t *scripts[MOD_SLOTS];
    const uint8_t *terrains[MOD_SLOTS];
    const uint8_t *lenses[MOD_SLOTS];
    uint8_t lensCount,lens;
    uint8_t count, rejected, active, scriptCount, landCount, land;
} ModRegistry;

// Scan a bounded ROM window. Isolated invalid slots and later duplicates are skipped.
void modsScan(ModRegistry *r, const uint8_t *bank, size_t bytes);
// Index 0 restores stock. Valid packs are numbered 1..count in slot order.
unsigned modSelect(ModRegistry *r, unsigned index);
// Returns indices 16..255 of one row, or NULL to request original colours.
const uint16_t *modColors(const ModRegistry *r, unsigned phase);
