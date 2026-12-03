# RUN: not llvm-mc -triple=rd32i -filetype=obj %s -o %t 2>&1 | FileCheck %s

# CHECK: :[[#@LINE+1]]:{{[0-9]+}}: error: unsupported RD32I relocation
.byte external
# CHECK: :[[#@LINE+1]]:{{[0-9]+}}: error: unsupported RD32I relocation
.short external
# CHECK: :[[#@LINE+1]]:{{[0-9]+}}: error: unsupported RD32I relocation
.quad external
