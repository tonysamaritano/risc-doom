// REQUIRES: rd32i-registered-target
// RUN: %clang --target=rd32i-unknown-none-elf -ffreestanding -O2 -S %s -o - | FileCheck %s --check-prefix=BASE
// RUN: %clang --target=rd32i-unknown-none-elf -march=rd32i -ffreestanding -O2 -S %s -o - | FileCheck %s --check-prefix=BASE
// RUN: %clang --target=rd32i-unknown-none-elf -march=rd32im -ffreestanding -DEXPECT_M -O2 -S %s -o - | FileCheck %s --check-prefix=EXT
// RUN: %clang --target=rd32i-unknown-none-elf -march=rd32im -ffreestanding -DEXPECT_M -O2 -c %s -o %t.o
// RUN: llvm-readobj --file-headers --relocations %t.o | FileCheck %s --check-prefix=OBJ --implicit-check-not=__mulsi3
// RUN: %clang --target=rd32i-unknown-none-elf -ffreestanding -DTEST_FUNCTION_TARGET -Werror -O2 -S %s -o - | FileCheck %s --check-prefixes=BASE,MIXED
// RUN: %clang --target=rd32i-unknown-none-elf -march=rd32im -ffreestanding -DTEST_FUNCTION_TARGET -DEXPECT_M -Werror -O2 -S %s -o - | FileCheck %s --check-prefixes=EXT,MIXED

#if !defined(__rd32i__) || defined(__rd32im__) != defined(EXPECT_M)
#error unexpected RD32I architecture macros
#endif

unsigned product(unsigned a, unsigned b) { return a * b; }

// BASE-LABEL: product:
// BASE: jal r1, __mulsi3
// EXT-LABEL: product:
// EXT: mul r{{[0-9]+}}, r{{[0-9]+}}, r{{[0-9]+}}

// OBJ: Format: elf32-rd32i
// OBJ: Machine: EM_RD32I (0xD032)

#ifdef TEST_FUNCTION_TARGET
__attribute__((target("m"))) unsigned product_with_m(unsigned a, unsigned b) {
  return a * b;
}

// MIXED-LABEL: product_with_m:
// MIXED: mul r{{[0-9]+}}, r{{[0-9]+}}, r{{[0-9]+}}

__attribute__((target("no-m"))) unsigned product_without_m(unsigned a,
                                                          unsigned b) {
  return a * b;
}

// MIXED-LABEL: product_without_m:
// MIXED: jal r1, __mulsi3
#endif
