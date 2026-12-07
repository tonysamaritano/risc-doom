# RUN: llvm-mc -triple=rd32i -mattr=+dfix,+dspot,+dlbux -show-encoding %s | FileCheck %s
# RUN: not llvm-mc -triple=rd32i -mattr=+m %s 2>&1 | FileCheck %s --check-prefix=NEEDS-D
# RUN: not llvm-mc -triple=rd32i -mattr=+dspot,+dlbux %s 2>&1 | FileCheck %s --check-prefix=NEEDS-FIX
# RUN: not llvm-mc -triple=rd32i -mattr=+dfix,+dlbux %s 2>&1 | FileCheck %s --check-prefix=NEEDS-SPOT
# RUN: not llvm-mc -triple=rd32i -mattr=+dfix,+dspot %s 2>&1 | FileCheck %s --check-prefix=NEEDS-LBUX
# RUN: sed -n 's/^# CHECK:.*encoding: //p' %s > %t
# RUN: llvm-mc -triple=rd32i -mattr=+dfix,+dspot,+dlbux -disassemble -show-encoding %t | FileCheck %s
# RUN: not llvm-mc -triple=rd32i -mattr=+m,+dfix,+dspot,+dlbux,-dfix,-dspot,-dlbux -disassemble %t 2>&1 | FileCheck %s --check-prefix=DECODE-BASE
# RUN: not llvm-mc -triple=rd32i -mattr=+dfix -disassemble %t 2>&1 | FileCheck %s --check-prefix=DECODE-FIX
# RUN: not llvm-mc -triple=rd32i -mattr=+dspot -disassemble %t 2>&1 | FileCheck %s --check-prefix=DECODE-SPOT
# RUN: not llvm-mc -triple=rd32i -mattr=+dlbux -disassemble %t 2>&1 | FileCheck %s --check-prefix=DECODE-LBUX
# RUN: echo '[0xe3,0x81,0x20,0x02] [0xe3,0xa1,0x10,0x00] [0xe3,0xc1,0x20,0x00] [0x65,0x00,0x00,0x00] [0x67,0x00,0x00,0x00]' \
# RUN:   | not llvm-mc -triple=rd32i -mattr=+dfix,+dspot,+dlbux -disassemble 2>&1 | FileCheck %s --check-prefix=RESERVED

# NEEDS-D-COUNT-2: error: instruction requires the dfix extension (+dfix)
# NEEDS-D: error: instruction requires the dspot extension (+dspot)
# NEEDS-D-COUNT-2: error: instruction requires the dlbux extension (+dlbux)
# NEEDS-FIX-COUNT-2: error: instruction requires the dfix extension (+dfix)
# NEEDS-FIX-NOT: error:
# NEEDS-SPOT: error: instruction requires the dspot extension (+dspot)
# NEEDS-SPOT-NOT: error:
# NEEDS-LBUX-COUNT-2: error: instruction requires the dlbux extension (+dlbux)
# NEEDS-LBUX-NOT: error:

# DECODE-BASE-COUNT-5: warning: invalid instruction encoding
# DECODE-FIX-COUNT-3: warning: invalid instruction encoding
# DECODE-FIX-NOT: warning:
# DECODE-FIX: d.fixmul r3, r1, r2
# DECODE-FIX-NEXT: d.fixdiv r3, r1, r2
# DECODE-SPOT-COUNT-4: warning: invalid instruction encoding
# DECODE-SPOT-NOT: warning:
# DECODE-SPOT: d.spot r3, r1
# DECODE-LBUX-COUNT-3: warning: invalid instruction encoding
# DECODE-LBUX-NOT: warning:
# DECODE-LBUX: d.lbux r3, r1, r2
# DECODE-LBUX-NEXT: d.lbux r0, r1, r2
# RESERVED-COUNT-5: warning: invalid instruction encoding

d.fixmul r3, r1, r2
# CHECK: d.fixmul r3, r1, r2{{.*}}encoding: [0xe3,0x81,0x20,0x00]
d.fixdiv r3, r1, r2
# CHECK: d.fixdiv r3, r1, r2{{.*}}encoding: [0xe3,0x91,0x20,0x00]
d.spot r3, r1
# CHECK: d.spot r3, r1{{.*}}encoding: [0xe3,0xa1,0x00,0x00]
d.lbux r3, r1, r2
# CHECK: d.lbux r3, r1, r2{{.*}}encoding: [0xe3,0xb1,0x20,0x00]
d.lbux r0, r1, r2
# CHECK: d.lbux r0, r1, r2{{.*}}encoding: [0x63,0xb0,0x20,0x00]
