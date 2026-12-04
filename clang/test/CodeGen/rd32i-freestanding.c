// REQUIRES: rd32i-registered-target
// RUN: %clang --target=rd32i-unknown-none-elf -ffreestanding -emit-llvm -S %s -o - | FileCheck %s --check-prefix=IR
// RUN: %clang --target=rd32i-unknown-none-elf -ffreestanding -O0 -c %s -o %t.o
// RUN: llvm-readobj --file-headers --relocations %t.o | FileCheck %s --check-prefix=OBJ
// RUN: %clang --target=rd32i-unknown-none-elf -ffreestanding -O2 -c %s -o %t.o
// RUN: llvm-readobj --file-headers --relocations %t.o | FileCheck %s --check-prefix=OBJ
// RUN: %clang --target=rd32i-unknown-none-elf -ffreestanding -fsyntax-only -DINVALID_VARARGS -Xclang -verify %s

#include <stdarg.h>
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

int variadic(int count, ...) {
  va_list args, copy;
  va_start(args, count);
  int value = va_arg(args, int);
  va_copy(copy, args);
  const int *word = va_arg(args, const int *);
  const int *same_word = va_arg(copy, const int *);
  va_end(copy);
  va_end(args);
  return value + *word + *same_word;
}

int call_variadic(const int *word) {
  return variadic(2, (unsigned char)5, word);
}

// IR-LABEL: define{{.*}} i32 @variadic(i32 {{.*}}, ...)
// IR: call void @llvm.va_start.p0(ptr [[ARGS:%[0-9]+]])
// IR: va_arg ptr [[ARGS]], i32
// IR: call void @llvm.va_copy.p0(ptr [[COPY:%[0-9]+]], ptr [[ARGS]])
// IR: va_arg ptr [[ARGS]], ptr
// IR: va_arg ptr [[COPY]], ptr
// IR: call void @llvm.va_end.p0(ptr [[COPY]])
// IR: call void @llvm.va_end.p0(ptr [[ARGS]])
// IR-LABEL: define{{.*}} i32 @call_variadic(ptr {{.*}})
// IR: call i32 (i32, ...) @variadic(i32 noundef 2, i32 noundef 5, ptr {{.*}})

long long wide_variadic(int count, ...) {
  va_list args;
  va_start(args, count);
  long long value = va_arg(args, long long);
  va_end(args);
  return value;
}

long long call_wide_variadic(long long value) {
  return wide_variadic(1, value);
}

// IR-LABEL: define{{.*}} i64 @wide_variadic(i32 {{.*}}, ...)
// IR: va_arg ptr {{.*}}, i64
// IR-LABEL: define{{.*}} i64 @call_wide_variadic(i64 {{.*}})
// IR: call i64 (i32, ...) @wide_variadic(i32 noundef 1, i64 {{.*}})

double floating_variadic(int count, ...) {
  va_list args;
  va_start(args, count);
  double value = va_arg(args, double);
  va_end(args);
  return value;
}

double promote_float(float value) {
  return floating_variadic(1, value);
}

// IR-LABEL: define{{.*}} double @floating_variadic(i32 {{.*}}, ...)
// IR: va_arg ptr {{.*}}, double
// IR-LABEL: define{{.*}} double @promote_float(float {{.*}})
// IR: [[PROMOTED:%.*]] = fpext float {{.*}} to double
// IR: call double (i32, ...) @floating_variadic(i32 noundef 1, double noundef [[PROMOTED]])
// OBJ: R_RD32I_JAL __extendsfdf2

#ifdef INVALID_VARARGS
struct word_record {
  int value;
};

void invalid_va_arg(va_list args) {
  (void)va_arg(args, struct word_record); // expected-error {{RD32I variadic arguments require a 32-bit or 64-bit integer, a pointer, or a binary32 or binary64 floating-point type}}
}

void invalid_ellipsis(struct word_record record) {
  variadic(1, record); // expected-error {{RD32I variadic arguments require a 32-bit or 64-bit integer, a pointer, or a binary32 or binary64 floating-point type, but 'struct word_record' was specified}}
}
#endif
