; RUN: llc -mtriple=rd32i -O0 -verify-machineinstrs < %s | FileCheck %s
; RUN: llc -mtriple=rd32i -O2 -verify-machineinstrs < %s | FileCheck %s

declare void @use_address(ptr)

define i32 @indexed(ptr %base, i32 %index) {
; CHECK-LABEL: indexed:
; CHECK: slli [[BYTES:r[0-9]+]], r4, 2
; CHECK: add [[ADDR:r[0-9]+]], {{.*}}[[BYTES]]
; CHECK: lw r3, 0([[ADDR]])
  %address = getelementptr i32, ptr %base, i32 %index
  %word = load i32, ptr %address, align 4
  ret i32 %word
}

; The DAG can turn the offset into a disjoint OR because the base is aligned.
define void @aligned_stack_address() {
; CHECK-LABEL: aligned_stack_address:
; CHECK: addi r{{[0-9]+}}, r{{[0-9]+}}, 4
; CHECK: jal r1, use_address
  %storage = alloca [2 x i32], align 8
  %word = getelementptr inbounds [2 x i32], ptr %storage, i32 0, i32 1
  call void @use_address(ptr %word)
  ret void
}

; ADDI sign-extends the low twelve bits, including across the sign boundary.
define i32 @rounded_upper() {
; CHECK-LABEL: rounded_upper:
; CHECK: lui [[HI:r[0-9]+]], 524288
; CHECK-NEXT: addi r3, [[HI]], -1
  ret i32 2147483647
}

define i32 @upper_only() {
; CHECK-LABEL: upper_only:
; CHECK: lui r3, 524288
; CHECK-NEXT: jalr r0, r1, 0
  ret i32 -2147483648
}

define i32 @signed_low() {
; CHECK-LABEL: signed_low:
; CHECK: addi r3, r0, -2048
  ret i32 -2048
}
