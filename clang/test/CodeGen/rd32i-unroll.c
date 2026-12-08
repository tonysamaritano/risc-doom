// REQUIRES: rd32i-registered-target
// RUN: %clang --target=rd32i -O2 -Rpass=loop-unroll -S %s -o %t 2>&1 | FileCheck %s
// RUN: %clang --target=rd32i -Os -Rpass=loop-unroll -S %s -o %t 2>&1 | FileCheck --allow-empty --check-prefix=SIZE %s
// CHECK: remark: unrolled loop by a factor of 8
// CHECK: remark: unrolled loop by a factor of 4
// CHECK-NOT: remark: unrolled loop
// SIZE-NOT: remark: unrolled loop

typedef unsigned char byte;
void adjacent(byte *out, const byte *src, const byte *map, unsigned n) {
  for (unsigned i = 0; i < n; ++i)
    out[i] = map[src[i]];
}
void strided(byte *out, const byte *src, const byte *map, unsigned n) {
  for (unsigned i = 0; i < n; ++i)
    out[i * 320] = map[src[i]];
}

void copy(byte *out, const byte *src, unsigned n) {
  for (unsigned i = 0; i < n; ++i)
    out[i] = src[i];
}
