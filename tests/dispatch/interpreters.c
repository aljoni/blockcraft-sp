// Closed microbenchmark. No arbitrary user code. Both executors assume
// verified streams and valid operands and apply the same watchdog.
#include "ops.h"
#ifdef INTERNAL
#define PLACE FAST
#else
#define PLACE
#endif
PLACE void stackRun(const u16 *code, State state) {
    u32 v[8];
    unsigned sp=0, pc=0;
    for (unsigned fuel=32; fuel; --fuel) {
        u16 w=code[pc++];
        unsigned k=w>>8;
        switch (w&255) {
            case IMM: v[sp++]=k; break;
            case GET: v[sp++]=state[k]; break;
            case SET: state[k]=v[--sp]; break;
            case ADD: --sp; v[sp-1]+=v[sp]; break;
            case MUL: --sp; v[sp-1]*=v[sp]; break;
            case XOR: --sp; v[sp-1]^=v[sp]; break;
            case GE:  --sp; v[sp-1]=v[sp-1]>=v[sp]; break;
            case JFALSE: if (!v[--sp]) pc=k; break;
            case RET: return;
            default: return;
        }
    }
}
PLACE void registerRun(const Instruction *code, State state) {
    u32 v[8];
    unsigned pc=0;
    for (unsigned fuel=32; fuel; --fuel) {
#ifdef BYTE_FETCH
        Instruction w=code[pc++];
#else
        u32 packed;
        __builtin_memcpy(&packed,&code[pc++],sizeof packed);
        Instruction w={(u8)packed,(u8)(packed>>8),(u8)(packed>>16),(u8)(packed>>24)};
#endif
        switch (w.op) {
            case IMM: v[w.dst]=w.a; break;
            case GET: v[w.dst]=state[w.a]; break;
            case SET: state[w.dst]=v[w.a]; break;
            case ADD: v[w.dst]=v[w.a]+v[w.b]; break;
            case MUL: v[w.dst]=v[w.a]*v[w.b]; break;
            case XOR: v[w.dst]=v[w.a]^v[w.b]; break;
            case GE:  v[w.dst]=v[w.a]>=v[w.b]; break;
            case JFALSE: if (!v[w.dst]) pc=w.a; break;
            case RET: return;
            default: return;
        }
    }
}
