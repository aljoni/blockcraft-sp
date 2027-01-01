.syntax unified
.cpu arm7tdmi
.arm
.section .boot,"ax"
.global _start
_start:
    b start
    .space 188
start:
    add pc,pc,#4            @ jump from C0 over optional GPIO to CC
    .space 8                @ leave ROM GPIO registers unused
init_body:
    mov r0,#0x04000000
    mov r1,#0
    strh r1,[r0,#0]          @ BG and OBJ disabled
    str r1,[r0,#0x208]       @ IME
    msr cpsr_c,#0xd2
    ldr sp,=0x03007f98
    msr cpsr_c,#0xdf         @ system mode, IRQ and FIQ masked
    ldr sp,=0x03007e00
    ldr r0,=__rom_hot
    ldr r1,=__hot
    ldr r2,=__endhot
1:  cmp r1,r2
    ldrlo r3,[r0],#4
    strlo r3,[r1],#4
    blo 1b
    @ Fill unused system and IRQ stack space for read-only watermarks.
    ldr r1,=__endhot
    ldr r2,=0x03007f98
    ldr r3,=0xa15c7349
3:  cmp r1,r2
    strlo r3,[r1],#4
    blo 3b
    ldr r1,=__bss
    ldr r2,=__endbss
    mov r3,#0
2:  cmp r1,r2
    strlo r3,[r1],#4
    blo 2b
    ldr r0,=openSP
    bx r0

@ BIOS saves r0-r3,r12,lr and calls this ARM routine through 03007ffc.
.section .iwram.keys,"ax"
.align 2
.global enable_keys
.type enable_keys,%function
enable_keys:
    ldr r0,=0x03007ffc
    ldr r1,=on_blank
    str r1,[r0]
    mov r0,#0x04000000
    mov r1,#8
    strh r1,[r0,#4]
    add r0,r0,#0x200
    mov r1,#1
    strh r1,[r0,#2]
    strh r1,[r0]
    strh r1,[r0,#8]
    msr cpsr_c,#0x5f
    bx lr
on_blank:
    mov r0,#0x04000000
    add r0,r0,#0x100
    ldrh r1,[r0,#0x30]
    add r0,r0,#0x100
    mov r2,#1
    strh r2,[r0,#2]
    bic r1,r1,#0xfc00       @ ignore the six unused KEYINPUT bits
    eor r1,r1,#0x300
    eor r1,r1,#255
    ldr r0,=keyLatch
    ldr r2,[r0]
    bic r3,r1,r2
    orr r3,r3,r2,lsr#16
    orr r1,r1,r3,lsl#16
    str r1,[r0]
    push {r4,lr}
    ldr r0,=onRefresh
    mov lr,pc
    bx r0
    pop {r4,lr}
    bx lr
