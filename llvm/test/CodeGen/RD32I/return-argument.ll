; RUN: llc -mtriple=rd32i -O0 -verify-machineinstrs < %s | FileCheck %s
; RUN: llc -mtriple=rd32i -O2 -verify-machineinstrs < %s | FileCheck %s

define i32 @return_eighth(i32 %a0, i32 %a1, i32 %a2, i32 %a3, i32 %a4, i32 %a5, i32 %a6, i32 %a7) {
; CHECK-LABEL: return_eighth:
; CHECK: addi r3, r10, 0
; CHECK-NEXT: jalr r0, r1, 0
  ret i32 %a7
}
