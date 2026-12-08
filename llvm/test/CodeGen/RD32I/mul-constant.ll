; RUN: llc -mtriple=rd32i -mattr=+m -O2 -verify-machineinstrs < %s | FileCheck %s
; RUN: llc -mtriple=rd32i -O2 -verify-machineinstrs < %s | FileCheck %s --check-prefix=BASE

define i32 @times7(i32 %x) {
; CHECK-LABEL: times7:
; CHECK: slli [[SHIFT:r[0-9]+]], r3, 3
; CHECK-NEXT: sub r3, [[SHIFT]], r3
; BASE-LABEL: times7:
; BASE: slli
; BASE: sub
  %p = mul i32 %x, 7
  ret i32 %p
}

define i32 @times320(i32 %x) {
; CHECK-LABEL: times320:
; CHECK-DAG: slli [[HI:r[0-9]+]], r3, 8
; CHECK-DAG: slli [[LO:r[0-9]+]], r3, 6
; CHECK: add r3,
  %p = mul i32 %x, 320
  ret i32 %p
}

define i32 @variable(i32 %x, i32 %y) {
; CHECK-LABEL: variable:
; CHECK: mul r3, r3, r4
  %p = mul i32 %x, %y
  ret i32 %p
}
