// OSVM 1 and 2. API boundaries carry values and numeric identifiers only.
#pragma once
#include <stddef.h>
#include <stdint.h>
enum { VM_COUNT=8, VM_WEIGHT=256, VM_QUEUE=8, VM_OPS=64, VM_GLOBAL=128 };
enum { VM_LOAD, VM_PLACE, VM_REMOVE, VM_DAY, VM_TICK, VM_SECOND, VM_RISE,
       VM_SET, VM_DIVE, VM_EMERGE };
enum { Q_GET, Q_HEIGHT, Q_SURFACE, Q_SOLID, Q_WATER };
typedef struct {
    const uint8_t *header, *fx, *constants, *entries, *code;
    uint32_t state[16], ticks, dropped;
    uint16_t due[8], period[8];
    struct { uint8_t function, block; } queue[VM_QUEUE];
    uint32_t keys[VM_QUEUE], random;
    uint8_t costs[8];
    uint8_t head, pending, effects, fault;
} VM;
typedef struct {
    VM vm[VM_COUNT];
    unsigned active, cursor, seed, wet, weight, refused;
    int (*query)(unsigned op, int x, int y, int z);
    uint32_t edits[2*VM_COUNT];
    uint8_t owner[2*VM_COUNT], pending, cooldown;
} Scripts;
typedef struct { uint32_t day, player[4]; } Inputs;

// Only accept immutable ROM payloads checked by the registry.
int vmValid(const uint8_t *p, size_t length);
void vmSet(Scripts *s, unsigned index, const uint8_t *payload); // NULL disables
void vmEventAt(Scripts *s,unsigned event,unsigned block,uint32_t key);
void vmEvent(Scripts *s, unsigned event, unsigned block);
unsigned vmTick(Scripts *s, const Inputs *in);
