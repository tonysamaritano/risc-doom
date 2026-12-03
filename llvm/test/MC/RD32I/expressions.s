# RUN: llvm-mc -triple=rd32i -filetype=obj %s -o %t
# RUN: llvm-readobj --hex-dump=.text %t | FileCheck %s

.equ low_byte, 79
addi r3, r0, low_byte
beq r1, r0, sp
jal r1, r2
sp:
li r6, 0xffffffff
r2:
not r7, sp
.p2align 4
ret

# CHECK: 8301f004 0d820000 8f400000 0303f0ff
# CHECK: 8343f1ff 03000000 03000000 03000000
# CHECK: 11800000
