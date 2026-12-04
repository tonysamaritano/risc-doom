// REQUIRES: rd32i-registered-target
// RUN: %clang --target=rd32i-unknown-none-elf -ffreestanding -emit-llvm -S %s -o - | FileCheck %s --check-prefix=IR
// RUN: %clang --target=rd32i-unknown-none-elf -ffreestanding -O0 -c %s -o %t.o
// RUN: llvm-readobj --file-headers --relocations %t.o | FileCheck %s --check-prefix=OBJ
// RUN: %clang --target=rd32i-unknown-none-elf -ffreestanding -O2 -c %s -o %t.o
// RUN: llvm-readobj --file-headers --relocations %t.o | FileCheck %s --check-prefix=OBJ

#include <stdint.h>

#if !defined(__rd32i__) || !defined(__ELF__) || __STDC_HOSTED__ != 0
#error expected freestanding RD32I ELF
#endif

_Static_assert(__BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__, "byte order");
_Static_assert(sizeof(int) == 4, "int width");
_Static_assert(sizeof(long) == 4, "long width");
_Static_assert(sizeof(void *) == 4, "pointer width");
_Static_assert(_Alignof(long long) == 4, "long long ABI alignment");

extern uint32_t callee(uint32_t value, uint32_t *word);

uint32_t entry(uint32_t *word, uint32_t value) {
  return callee(value + 1, word);
}

// IR: target datalayout = "e-m:e-p:32:32-n32-S128"
// IR: target triple = "rd32i-unknown-none-elf"
// IR-LABEL: define{{.*}} i32 @entry(ptr {{.*}}, i32 {{.*}})
// IR: call i32 @callee(i32 {{.*}}, ptr {{.*}})

// OBJ: Format: elf32-rd32i
// OBJ: Machine: EM_RD32I (0xD032)
// OBJ: R_RD32I_JAL callee
