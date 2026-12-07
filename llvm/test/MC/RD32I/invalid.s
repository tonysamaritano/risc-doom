# RUN: not llvm-mc -triple=rd32i %s 2>&1 | FileCheck %s

# CHECK: :[[#@LINE+1]]:{{[0-9]+}}: error:
add r32, r1, r2
# CHECK: :[[#@LINE+1]]:{{[0-9]+}}: error:
add r2, r1
# CHECK: :[[#@LINE+1]]:{{[0-9]+}}: error:
mul r1, r2, r3
# CHECK: :[[#@LINE+1]]:{{[0-9]+}}: error:
addi r1, r0, 2048
# CHECK: :[[#@LINE+1]]:{{[0-9]+}}: error:
andi r1, r0, -2049
# CHECK: :[[#@LINE+1]]:{{[0-9]+}}: error:
lui r2, 1048576
# CHECK: :[[#@LINE+1]]:{{[0-9]+}}: error:
slli r0, r1, -1
# CHECK: :[[#@LINE+1]]:{{[0-9]+}}: error:
srai r1, r0, 32
# CHECK: :[[#@LINE+1]]:{{[0-9]+}}: error:
lw r1, 2048(r3)
# CHECK: :[[#@LINE+1]]:{{[0-9]+}}: error:
sw r2, -2049(r3)
# CHECK: :[[#@LINE+1]]:{{[0-9]+}}: error:
beq r0, r1, 4096
# CHECK: :[[#@LINE+1]]:{{[0-9]+}}: error:
bne r0, r1, -4098
# CHECK: :[[#@LINE+1]]:{{[0-9]+}}: error:
jal r0, 1048576
# CHECK: :[[#@LINE+1]]:{{[0-9]+}}: error:
jal r0, -1048578
# CHECK: :[[#@LINE+1]]:{{[0-9]+}}: error:
blt r1, r2, 3
# CHECK: :[[#@LINE+1]]:{{[0-9]+}}: error:
jal r0, 1
# CHECK: :[[#@LINE+1]]:{{[0-9]+}}: error:
csrr r3, 5
# CHECK: :[[#@LINE+1]]:{{[0-9]+}}: error:
csrw trap_value, r1
# CHECK: :[[#@LINE+1]]:{{[0-9]+}}: error:
csrw 2, r1
# CHECK: :[[#@LINE+1]]:{{[0-9]+}}: error:
csrw 5, r1
# CHECK: :[[#@LINE+1]]:{{[0-9]+}}: error:
li r0, 0x100000000
