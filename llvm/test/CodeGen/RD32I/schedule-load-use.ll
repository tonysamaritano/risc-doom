; RUN: llc -O2 -mtriple=rd32i -verify-machineinstrs < %s | FileCheck %s

; Issue independent ALU work while the loaded word is unavailable.
define i32 @load_use(ptr %p, i32 %x, i32 %y) {
; CHECK-LABEL: load_use:
; CHECK: lw [[WORD:r[0-9]+]], 0(r3)
; CHECK-NEXT: xor [[MASK:r[0-9]+]], r4, r5
; CHECK-NEXT: sub {{r[0-9]+}}, [[WORD]], [[MASK]]
  %a = load i32, ptr %p
  %b = add i32 %a, 17
  %c = xor i32 %x, %y
  %d = sub i32 %b, %c
  ret i32 %d
}
