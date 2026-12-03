# RUN: not llvm-mc -triple=rd32i -filetype=obj %s -o %t 2>&1 | FileCheck %s

# CHECK: :[[#@LINE+1]]:{{[0-9]+}}: error:
beq r3, r0, end
# CHECK: :[[#@LINE+1]]:{{[0-9]+}}: error:
jal r1, end+1
.space 4096
end:
