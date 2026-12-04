# RUN: llvm-mc -triple=rd32i -mattr=+m -show-encoding %s | FileCheck %s
# RUN: not llvm-mc -triple=rd32i %s 2>&1 | FileCheck %s --check-prefix=NEEDS-M
# RUN: not llvm-mc -triple=rd32i -mattr=+m,-m %s 2>&1 | FileCheck %s --check-prefix=NEEDS-M
# RUN: sed -n 's/^# CHECK:.*encoding: //p' %s > %t
# RUN: llvm-mc -triple=rd32i -mattr=+m -disassemble -show-encoding %t | FileCheck %s
# RUN: not llvm-mc -triple=rd32i -disassemble %t 2>&1 | FileCheck %s --check-prefix=DECODE-BASE
# RUN: echo '[0xe1,0x81,0x20,0x02]' | not llvm-mc -triple=rd32i -mattr=+m -disassemble 2>&1 \
# RUN:   | FileCheck %s --check-prefix=RESERVED

# NEEDS-M-COUNT-8: error: instruction requires the RD32IM extension (+m)
# DECODE-BASE-COUNT-8: warning: invalid instruction encoding
# RESERVED: warning: invalid instruction encoding

mul r3, r1, r2
# CHECK: mul r3, r1, r2{{.*}}encoding: [0xe1,0x81,0x20,0x00]
mulh r3, r1, r2
# CHECK: mulh r3, r1, r2{{.*}}encoding: [0xe1,0x91,0x20,0x00]
mulhsu r3, r1, r2
# CHECK: mulhsu r3, r1, r2{{.*}}encoding: [0xe1,0xa1,0x20,0x00]
mulhu r3, r1, r2
# CHECK: mulhu r3, r1, r2{{.*}}encoding: [0xe1,0xb1,0x20,0x00]
div r3, r1, r2
# CHECK: div r3, r1, r2{{.*}}encoding: [0xe1,0xc1,0x20,0x00]
divu r3, r1, r2
# CHECK: divu r3, r1, r2{{.*}}encoding: [0xe1,0xd1,0x20,0x00]
rem r3, r1, r2
# CHECK: rem r3, r1, r2{{.*}}encoding: [0xe1,0xe1,0x20,0x00]
remu r31, r30, r29
# CHECK: remu r31, r30, r29{{.*}}encoding: [0xe1,0x7f,0xdf,0x01]
