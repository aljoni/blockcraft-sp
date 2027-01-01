// OSVM 1. API boundaries carry values and numeric identifiers only.
#pragma once
#include <stddef.h>
#include <stdint.h>
enum { VM_COUNT=4, VM_QUEUE=8, VM_OPS=64, VM_GLOBAL=128 };
enum { VM_LOAD, VM_PLACE, VM_REMOVE, VM_DAY };
typedef struct {
    const uint8_t *header, *fx, *constants, *entries, *code;
    uint32_t state[16], ticks, dropped;
    uint16_t due[8], period[8];
    struct { uint8_t function, block; } queue[VM_QUEUE];
    uint8_t head, pending, effects, fault;
} VM;
typedef struct {
    VM vm[VM_COUNT];
    unsigned active, cursor;
} Scripts;
typedef struct { uint32_t day, player[4]; } Inputs;

// Only accept immutable ROM payloads checked by the registry.
int vmValid(const uint8_t *p, size_t length);
void vmSet(Scripts *s, unsigned index, const uint8_t *payload); // NULL disables
void vmEvent(Scripts *s, unsigned event, unsigned block);
unsigned vmTick(Scripts *s, const Inputs *in);
