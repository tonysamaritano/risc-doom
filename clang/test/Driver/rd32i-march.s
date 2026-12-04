# REQUIRES: rd32i-registered-target
# RUN: %clang --target=rd32i-unknown-none-elf -march=rd32im -c %s -o %t.o
# RUN: not %clang --target=rd32i-unknown-none-elf -c %s -o %t.o 2>&1 | FileCheck %s --check-prefix=BASE
# RUN: not %clang --target=rd32i-unknown-none-elf -march=rd32im -march=rd32i -c %s -o %t.o 2>&1 | FileCheck %s --check-prefix=BASE
# RUN: not %clang --target=rd32i-unknown-none-elf -march=rd32ix -c %s -o %t.o 2>&1 | FileCheck %s --check-prefix=INVALID

# BASE: error: instruction requires the RD32IM extension (+m)
# BASE-NEXT: mul r3, r4, r5
# INVALID: error: unsupported argument 'rd32ix' to option '-march='

mul r3, r4, r5
