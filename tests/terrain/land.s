.section .rodata,"a"
.balign 4
.global alpine
alpine:
.incbin "build/landlab/alpine.ospk"
.global archipelago
archipelago:
.incbin "build/landlab/archipelago.ospk"
