.syntax unified
.cpu arm7tdmi
.arm
.section .iwram.math,"ax"
.global __aeabi_uidiv, __aeabi_uidivmod, __aeabi_idiv, __aeabi_idivmod
.type __aeabi_uidiv,%function
.type __aeabi_idiv,%function
.type __aeabi_uidivmod,%function
.type __aeabi_idivmod,%function
__aeabi_uidiv:
__aeabi_uidivmod:
    mov r2,#1
    mov r3,#0
    cmp r1,#0
    bxeq lr
1:  cmp r1,#0x80000000
    bhs 2f
    cmp r1,r0
    movlo r1,r1,lsl#1
    movlo r2,r2,lsl#1
    blo 1b
2:  cmp r0,r1
    subhs r0,r0,r1
    orrhs r3,r3,r2
    mov r1,r1,lsr#1
    movs r2,r2,lsr#1
    bne 2b
    mov r1,r0
    mov r0,r3
    bx lr
__aeabi_idiv:
__aeabi_idivmod:
    push {r4,r5,r6,lr}
    mov r4,r0
    eor r5,r0,r1
    cmp r0,#0
    rsblt r0,r0,#0
    cmp r1,#0
    rsblt r1,r1,#0
    bl __aeabi_uidiv
    cmp r4,#0
    rsblt r1,r1,#0
    cmp r5,#0
    rsblt r0,r0,#0
    pop {r4,r5,r6,lr}
    bx lr
@ Low half of a 64x64 product for the alternate Thumb build.
.section .iwram.mul,"ax"
.global __aeabi_lmul
.type __aeabi_lmul,%function
__aeabi_lmul:
    mul r12,r1,r2
    mla r12,r0,r3,r12
    mov r3,r0
    umull r0,r1,r3,r2
    add r1,r1,r12
    bx lr
