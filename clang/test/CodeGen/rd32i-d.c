// REQUIRES: rd32i-registered-target
// RUN: %clang --target=rd32i-unknown-none-elf -march=rd32imd -S -O2 %s -o - | FileCheck %s --check-prefix=D
// RUN: %clang --target=rd32i-unknown-none-elf -march=rd32imd -S -emit-llvm -O2 %s -o - | FileCheck %s --check-prefix=IR
// RUN: %clang --target=rd32i-unknown-none-elf -march=rd32imd -c -O2 %s -o %t.o
// RUN: %clang --target=rd32i-unknown-none-elf -march=rd32im -S -O2 -DSKIP_BUILTINS %s -o - | FileCheck %s --check-prefix=BASE
// RUN: %clang --target=rd32i-unknown-none-elf -march=rd32i+dfix -S -O2 -DONLY_FIX %s -o - | FileCheck %s --check-prefix=FIX
// RUN: %clang --target=rd32i-unknown-none-elf -march=rd32i+dspot -S -O2 -DONLY_SPOT %s -o - | FileCheck %s --check-prefix=SPOT
// RUN: %clang --target=rd32i-unknown-none-elf -march=rd32i+dlbux -S -O2 -DONLY_LBUX %s -o - | FileCheck %s --check-prefix=LBUX
// RUN: not %clang --target=rd32i-unknown-none-elf -march=rd32im -S %s -o - 2>&1 | FileCheck %s --check-prefix=NEEDS-MUL
// RUN: not %clang --target=rd32i-unknown-none-elf -march=rd32im -DSKIP_MUL -S %s -o - 2>&1 | FileCheck %s --check-prefix=NEEDS-DIV
// RUN: not %clang --target=rd32i-unknown-none-elf -march=rd32im+dfix -S %s -o - 2>&1 | FileCheck %s --check-prefix=NEEDS-SPOT
// RUN: not %clang --target=rd32i-unknown-none-elf -march=rd32im+dfix+dspot -S %s -o - 2>&1 | FileCheck %s --check-prefix=NEEDS-LBUX

#if defined(ONLY_FIX)
#if !defined(__rd32i_dfix__) || defined(__rd32i_dspot__) ||                     \
    defined(__rd32i_dlbux__) || defined(__rd32im__)
#error unexpected RD32I feature macros
#endif
#elif defined(ONLY_SPOT)
#if defined(__rd32i_dfix__) || !defined(__rd32i_dspot__) ||                     \
    defined(__rd32i_dlbux__) || defined(__rd32im__)
#error unexpected RD32I feature macros
#endif
#elif defined(ONLY_LBUX)
#if defined(__rd32i_dfix__) || defined(__rd32i_dspot__) ||                      \
    !defined(__rd32i_dlbux__) || defined(__rd32im__)
#error unexpected RD32I feature macros
#endif
#elif defined(SKIP_BUILTINS)
#if defined(__rd32i_dfix__) || defined(__rd32i_dspot__) ||                     \
    defined(__rd32i_dlbux__) || !defined(__rd32im__)
#error unexpected RD32I feature macros
#endif
#endif

#if !defined(SKIP_BUILTINS) && !defined(ONLY_SPOT) && !defined(ONLY_LBUX)
#ifndef SKIP_MUL
int fixmul(int a, int b) {
  // D-LABEL: fixmul:
  // D: d.fixmul r3, r3, r4
  // FIX-LABEL: fixmul:
  // FIX: d.fixmul r3, r3, r4
  // IR-LABEL: @fixmul(
  // IR: call i32 @llvm.rd32i.d.fixmul(i32 %{{.*}}, i32 %{{.*}})
  // NEEDS-MUL: '__builtin_rd32i_d_fixmul' needs target feature dfix
  return __builtin_rd32i_d_fixmul(a, b);
}
#endif

int fixdiv(int a, int b) {
  // D-LABEL: fixdiv:
  // D: d.fixdiv r3, r3, r4
  // FIX-LABEL: fixdiv:
  // FIX: d.fixdiv r3, r3, r4
  // IR-LABEL: @fixdiv(
  // IR: call i32 @llvm.rd32i.d.fixdiv(i32 %{{.*}}, i32 %{{.*}})
  // NEEDS-DIV: '__builtin_rd32i_d_fixdiv' needs target feature dfix
  return __builtin_rd32i_d_fixdiv(a, b);
}
#endif

#if !defined(SKIP_BUILTINS) && !defined(ONLY_FIX) && !defined(ONLY_LBUX)
unsigned spot(unsigned x) {
  // D-LABEL: spot:
  // D: d.spot r3, r3
  // SPOT-LABEL: spot:
  // SPOT: d.spot r3, r3
  // IR-LABEL: @spot(
  // IR: call i32 @llvm.rd32i.d.spot(i32 %{{.*}})
  // NEEDS-SPOT: '__builtin_rd32i_d_spot' needs target feature dspot
  return __builtin_rd32i_d_spot(x);
}
#endif

#if !defined(SKIP_BUILTINS) && !defined(ONLY_FIX) && !defined(ONLY_SPOT)
unsigned lbux(const unsigned char *p, unsigned i) {
  // D-LABEL: lbux:
  // D: d.lbux r3, r3, r4
  // LBUX-LABEL: lbux:
  // LBUX: d.lbux r3, r3, r4
  // IR-LABEL: @lbux(
  // IR: call i32 @llvm.rd32i.d.lbux(ptr %{{.*}}, i32 %{{.*}})
  // NEEDS-LBUX: '__builtin_rd32i_d_lbux' needs target feature dlbux
  return __builtin_rd32i_d_lbux(p, i);
}
#endif

int implied_fixmul(int a, int b) {
  // D-LABEL: implied_fixmul:
  // D: d.fixmul r3, {{r3, r4|r4, r3}}
  // BASE-LABEL: implied_fixmul:
  // BASE: mul
  // BASE-NOT: d.fixmul
  return (int)(((long long)a * b) >> 16);
}

unsigned implied_spot(unsigned xy) {
  // D-LABEL: implied_spot:
  // D: d.spot r3, r3
  // BASE-LABEL: implied_spot:
  // BASE-NOT: d.spot
  return ((xy >> 4) & 0xfc0) | (xy >> 26);
}

unsigned implied_lbux(const unsigned char *p, unsigned i) {
  // D-LABEL: implied_lbux:
  // D: d.lbux r3, r3, r4
  // BASE-LABEL: implied_lbux:
  // BASE: add
  // BASE-NEXT: lbu
  return p[i];
}

unsigned immediate_lbu(const unsigned char *p) {
  // D-LABEL: immediate_lbu:
  // D: lbu r3, 17(r3)
  return p[17];
}

int signed_byte_load(const signed char *p, unsigned i) {
  // D-LABEL: signed_byte_load:
  // D: add
  // D-NEXT: lb
  return p[i];
}

void volatile_indexed_read(const volatile unsigned char *p, unsigned i) {
  // D-LABEL: volatile_indexed_read:
  // D: d.lbux
  p[i];
}
