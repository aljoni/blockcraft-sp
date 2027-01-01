// Synthetic, immutable fixtures only. These are not OSPK opcodes.
#include "hw.h"
enum { IMM, GET, SET, ADD, MUL, XOR, GE, JFALSE, RET };
typedef struct __attribute__((aligned(4))) { u8 op, dst, a, b; } Instruction;
typedef u32 State[3];
void stackRun(const u16 *code, State state);
void registerRun(const Instruction *code, State state);
enum { REPEATS = 511, READY = 0x52534c54 };

_Static_assert(sizeof(Instruction)==4 && sizeof(u16)==2,"wrong bytecode sizes");
