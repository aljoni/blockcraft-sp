#include "vm.h"
enum {
    RET, CONST, STATE, SAVE, LOCAL, STORE, BLOCK, TIME, PLAYER, NOT, NEG, ADD, SUB,
    MUL, DIV, MOD, EQ, NE, LT, LE, GT, GE, JMP, JZ, EFFECT, AFTER, EVERY, TICKS, AND, OR,
    COORD, SEED, WET, RANDOM, GET, HEIGHT, SURFACE, SOLID, WATER_TEST, SET, REMOVE
};

static unsigned weight(unsigned op) {
    if (op==SET || op==REMOVE) return 80;
    if (op>=GET && op<=WATER_TEST) return 8;
    return op==DIV || op==MOD || op==RANDOM ? 6 : 1;
}
static unsigned u16(const uint8_t *p) { return p[0]+256u*p[1]; }
static uint32_t word(const uint8_t *p) { return u16(p) | u16(p+2)<<16; }

// A forward-only CFG permits a single pass over each function. At a join both
// arms must have left the same depth, including the fallthrough edge.
static int meet(uint8_t *depth, unsigned dst, unsigned h) {
    if (depth[dst]!=255 && depth[dst]!=h) return 0;
    depth[dst]=h;
    return 1;
}
int vmValid(const uint8_t *p,size_t length) {
    if (length<32 || word(p)!=0x4d56534f || (p[4]!=1 && p[4]!=2) || p[5]!=p[4] ||
        !p[6] || p[6]>8 || p[7]>32 || p[8]>16 || p[9]>16 || p[10]>16 ||
        p[11]>4 || u16(p+12)>240 || p[14]>2 || p[15]>VM_OPS) return 0;
    const unsigned nw=u16(p+12), base=32*p[4]+32*p[14];
    unsigned start=base+4*(p[11]+p[7]+p[8]+p[6]);
    if (length!=start+2*(nw+(nw&1))) return 0;
    if ((nw&1) && u16(p+start+2*nw)) return 0;
    int modern=p[4]==2;
    unsigned maximum=0;
    if (modern) {
        if (p[26]>3 || p[27] || u16(p+30) || !p[32] || p[63]) return 0;
        for (int i=32;i<63;i++) {
            unsigned c=p[i];
            if(!c)continue;
            if ((i>32 && !p[i-1]) || (c==' ' && (i==32 || !p[i+1])))return 0;
            if (!((c>='a' && c<='z') || (c>='A' && c<='Z') || (c>='0' && c<='9') ||
                   c==' ' || c=='+' || c=='-' || c=='.' || c=='/' || c==39 || c=='!' || c=='#'))return 0;
        }
    } else for (int j=20;j<32;j++) if (p[j]) return 0;
    unsigned any=0, first=0, high=0, longest=0;
    for (int j=16;j<(modern?26:20);j++) if (p[j]!=255) {
        if (p[j]>=p[6]) return 0;
        any=1;
    }
    if (!any) return 0;
    for (unsigned j=0;j<p[11];j++) {
        const uint8_t *fx=p+base+j*4;
        if (!fx[0] || fx[0]>15 || fx[1]>=12 || fx[3]>=128) return 0;
    }
    for (unsigned f=0;f<p[6];f++) {
        const uint8_t *entry=p+start-4*(p[6]-f);
        unsigned n=entry[2], charge=0;
        if (u16(entry)!=first || entry[3] || !n || n>VM_OPS || first+n>nw) return 0;
        if (longest<n) longest=n;
        uint8_t depth[VM_OPS];
        for (unsigned i=1;i<n;i++) depth[i]=255;
        depth[0]=0;
        for (unsigned i=0;i<n;i++) {
            const uint8_t *inst=p+start+2*(first+i);
            unsigned op=inst[0], a=inst[1], h=depth[i], limit=1, pop=0, push=0;
            if (h==255 || ((op==RET)!=(i+1==n))) return 0;
            if (!modern && op>OR) return 0;
            charge+=weight(op);
            switch (op) {
            case COORD: limit=3; push=1; break;
            case SEED: case WET: push=1; break;
            case RANDOM: pop=push=1; break;
            case GET: case HEIGHT: case SURFACE: case SOLID: case WATER_TEST:
                if (!(p[26]&1)) return 0;
                pop=(op==HEIGHT||op==SURFACE)?2:3; push=1; break;
            case SET: case REMOVE:
                if (!(p[26]&2)) return 0;
                pop=op==SET?4:3; break;
            case RET: if (a || h) return 0; continue;
            case CONST: limit=p[7]; push=1; break;
            case STATE: case SAVE: limit=p[8]; pop=op==SAVE; push=!pop; break;
            case LOCAL: case STORE: limit=p[9]; pop=op==STORE; push=!pop; break;
            case PLAYER: limit=4; push=1; break;
            case TIME: case TICKS: case BLOCK: push=1; break;
            case NOT: case NEG: pop=push=1; break;
            case EFFECT: limit=p[11]; pop=1; break;
            case AFTER: case EVERY: limit=p[6]; pop=1; break;
            case JMP: case JZ:
                if (a<=i || a>=n || (op==JZ && !h)) return 0;
                if (!meet(depth,a,h-(op==JZ))) return 0;
                if (op==JMP) continue;
                pop=1; limit=n; break;
            default:
                if ((op<ADD || op>GE) && op!=AND && op!=OR) return 0;
                pop=2; push=1;
            }
            if (a>=limit || h<pop) return 0;
            h=h-pop+push;
            if (h>16 || !meet(depth,i+1,h)) return 0;
            if (high<h) high=h;
        }
        if (charge>224) return 0;
        if (charge>maximum) maximum=charge;
        first+=n;
    }
    return (!modern || maximum==u16(p+28)) && first==nw && high==p[10] && longest==p[15];
}

static void enqueue(VM *v,unsigned f,unsigned block,uint32_t key) {
    if (f==255) return;
    if (v->pending==VM_QUEUE) {
        if (v->dropped!=UINT32_MAX) v->dropped++;
        return;
    }
    unsigned tail=(v->head+v->pending++)&(VM_QUEUE-1);
    v->keys[tail]=key;
    v->queue[tail].function=f;
    v->queue[tail].block=block;
}
void vmSet(Scripts *s,unsigned index,const uint8_t *p) {
    VM *v=&s->vm[index];
    unsigned keep=0;
    for (unsigned k=0;k<s->pending;k++) if (s->owner[k]!=index) {
        s->edits[keep]=s->edits[k]; s->owner[keep++]=s->owner[k];
    }
    s->pending=keep;
    *v=(VM){0};
    s->active&=~(1u<<index);
    if (!p) return;
    v->header=p;
    v->fx=p+32*p[4]+32*p[14];
    v->constants=v->fx+4*p[11];
    const uint8_t *initial=v->constants+4*p[7];
    for (unsigned i=0;i<p[8];i++) v->state[i]=word(initial+4*i);
    v->entries=initial+4*p[8];
    v->code=v->entries+4*p[6];
    v->random=0x6d2b79f5u^s->seed;
    for (unsigned f=0;f<p[6];f++) {
        const uint8_t *entry=v->entries+4*f;
        const uint8_t *code=v->code+2*u16(entry);
        for (unsigned j=0;j<entry[2];j++) {
            v->costs[f]+=weight(code[2*j]);
            v->random=v->random*33+u16(code+2*j);
        }
    }
    enqueue(v,p[16+VM_LOAD],0,0);
    if (!s->active) s->cursor=0;
    s->active|=1u<<index;
}
void vmEvent(Scripts *s,unsigned event,unsigned block) {
    vmEventAt(s,event,block,0);
}
void vmEventAt(Scripts *s,unsigned event,unsigned block,uint32_t key) {
    for (unsigned i=0;i<VM_COUNT;i++) if (s->active>>i&1) {
        VM *v=s->vm+i;
        if (event<(v->header[4]==2?10u:4u)) enqueue(v,v->header[16+event],block,key);
    }
}
static int nearby(const Inputs *in,unsigned x,unsigned z) {
    return x<2048 && z<2048 && x+24-in->player[0]<=48 && z+24-in->player[2]<=48;
}

// i32 ALU uses unsigned bit patterns so wrapping is defined. Floor division
// corrects truncation towards zero. Avoid signed overflow even on host builds.
static int execute(Scripts *s,VM *v,const Inputs *in,const uint8_t *entry,unsigned head) {
    uint32_t key=v->keys[head], block=v->queue[head].block;
    uint32_t stack[16], local[16]={0};
    unsigned sp=0, pc=0;
    const uint8_t *code=v->code+2*u16(entry);
    for (unsigned fuel=entry[2];fuel;fuel--) {
        unsigned op=code[2*pc], a=code[2*pc+1];
        pc++;
        switch (op) {
        case RET: return 1;
        case CONST: stack[sp++]=word(v->constants+a*4); break;
        case STATE: stack[sp++]=v->state[a]; break;
        case SAVE: v->state[a]=stack[--sp]; break;
        case LOCAL: stack[sp++]=local[a]; break;
        case STORE: local[a]=stack[--sp]; break;
        case PLAYER: stack[sp++]=in->player[a]; break;
        case BLOCK: stack[sp++]=block; break;
        case COORD: stack[sp++]=a==0?key&2047:a==1?key>>22:(key>>11)&2047; break;
        case SEED: stack[sp++]=s->seed; break;
        case WET: stack[sp++]=s->wet; break;
        case RANDOM:
            if ((int32_t)stack[sp-1]<=0) return 0;
            v->random=v->random*1664525u+1013904223u;
            stack[sp-1]=((uint64_t)v->random*stack[sp-1])>>32;
            break;
        case GET: case HEIGHT: case SURFACE: case SOLID: case WATER_TEST: {
            unsigned z=stack[--sp], y=(op==HEIGHT||op==SURFACE)?0:stack[--sp];
            unsigned x=stack[sp-1];
            stack[sp-1]=nearby(in,x,z) && y<24 && s->query ?
                (unsigned)s->query(op-GET,x,y,z) : (op==SOLID||op==WATER_TEST?0u:~0u);
            break;
        }
        case SET: case REMOVE: {
            unsigned m=op==SET?stack[--sp]:0;
            unsigned z=stack[--sp], y=stack[--sp], x=stack[--sp];
            // At most two outstanding writes per owner. Commit after dispatch.
            unsigned mine=0;
            for(unsigned k=0;k<s->pending;k++) mine+=s->owner[k]==(unsigned)(v-s->vm);
            if (m<16 && nearby(in,x,z) && y>0 && y<24 && mine<2 && s->pending<2*VM_COUNT) {
                s->edits[s->pending]=x|(z<<11)|(y<<22)|(m<<27);
                s->owner[s->pending++]=v-s->vm;
            } else s->refused++;
            break;
        }
        case TIME: stack[sp++]=in->day; break;
        case TICKS: stack[sp++]=v->ticks; break;
        case NOT: stack[sp-1]=!stack[sp-1]; break;
        case NEG: stack[sp-1]=0u-stack[sp-1]; break;
        case JMP: pc=a; break;
        case JZ: if (!stack[--sp]) pc=a; break;
        case EFFECT: v->effects=(v->effects&~(1u<<a))|((!!stack[--sp])<<a); break;
        case AFTER: case EVERY: {
            unsigned delay=stack[--sp];
            if (!delay || delay>65535) return 0;
            v->due[a]=delay; v->period[a]=op==EVERY?delay:0;
            break;
        }
        default: {
            uint32_t y=stack[--sp], x=stack[sp-1], z;
            int32_t i=(int32_t)x,j=(int32_t)y;
            switch (op) {
            case ADD: z=x+y; break;
            case SUB: z=x-y; break;
            case MUL: z=x*y; break;
            case DIV: case MOD: {
                if (!j) return 0;
                if (j==-1) z=op==DIV?0u-x:0;
                else {
                    int32_t q=i/j, r=i%j;
                    int floor=r && ((i<0)!=(j<0));
                    z=op==DIV?(uint32_t)q-floor:(uint32_t)r+(floor?y:0);
                }
                break;
            }
            case EQ: z=x==y; break;
            case NE: z=x!=y; break;
            case LT: z=i<j; break;
            case LE: z=i<=j; break;
            case GT: z=i>j; break;
            case GE: z=i>=j; break;
            case AND: z=x&&y; break;
            case OR: z=x||y; break;
            default: return 0;
            }
            stack[sp-1]=z;
        }
        }
    }
    return 0;
}

unsigned vmTick(Scripts *s,const Inputs *in) {
    unsigned fuel=VM_GLOBAL, budget=VM_WEIGHT;
    for (unsigned k=0;k<VM_COUNT;k++) {
        unsigned i=(s->cursor+k)&(VM_COUNT-1);
        if (!(s->active>>i&1)) continue;
        VM *v=&s->vm[i];
        v->ticks++;
        if (v->header[4]==2) {
            if (!(v->ticks%60)) enqueue(v,v->header[16+VM_SECOND],0,0);
            if (v->dropped>=512) {
                vmSet(s,i,NULL); v->fault=2; v->dropped=512; continue;
            }
        }
        for (unsigned f=0;f<v->header[6];f++) if (v->due[f] && !--v->due[f]) {
            enqueue(v,f,0,0);
            v->due[f]=v->period[f];
        }
        // A tick is a best-effort update, never let it displace edits or timers.
        if (!v->pending && v->header[4]==2) enqueue(v,v->header[16+VM_TICK],0,0);
        if (!v->pending) continue;
        unsigned head=v->head;
        const uint8_t *entry=v->entries+4*v->queue[head].function;
        unsigned charge=v->costs[v->queue[head].function];
        if (entry[2]>fuel || charge>budget) continue;
        budget-=charge;
        fuel-=entry[2];
        v->head=(head+1)&(VM_QUEUE-1);
        v->pending--;
        if (!execute(s,v,in,entry,head)) {
            vmSet(s,i,NULL);
            v->fault=1;
        }
    }
    s->cursor=(s->cursor+1)&(VM_COUNT-1);
    s->weight=VM_WEIGHT-budget;
    return VM_GLOBAL-fuel;
}
