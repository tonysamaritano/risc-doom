; RUN: llc -mtriple=rd32i -O0 -verify-machineinstrs < %s | FileCheck %s
; RUN: llc -mtriple=rd32i -O2 -verify-machineinstrs < %s | FileCheck %s

define i32 @load_signed_byte(ptr %src) {
; CHECK-LABEL: load_signed_byte:
; CHECK: lb r3, -1(r3)
  %from = getelementptr i8, ptr %src, i32 -1
  %byte = load i8, ptr %from, align 1
  %word = sext i8 %byte to i32
  ret i32 %word
}

define i32 @load_unsigned_byte(ptr %src) {
; CHECK-LABEL: load_unsigned_byte:
; CHECK: lbu r3, 1(r3)
  %from = getelementptr i8, ptr %src, i32 1
  %byte = load i8, ptr %from, align 1
  %word = zext i8 %byte to i32
  ret i32 %word
}

define i32 @string_length(ptr %src) {
; CHECK-LABEL: string_length:
; CHECK: lbu [[BYTE:r[0-9]+]], 0({{r[0-9]+}})
; CHECK: beq [[BYTE]], {{r[0-9]+}}, .LBB
; CHECK: addi {{r[0-9]+}}, {{r[0-9]+}}, 1
entry:
  br label %loop

loop:
  %ptr = phi ptr [ %src, %entry ], [ %next.ptr, %next ]
  %len = phi i32 [ 0, %entry ], [ %next.len, %next ]
  %byte = load i8, ptr %ptr, align 1
  %done = icmp eq i8 %byte, 0
  br i1 %done, label %exit, label %next

next:
  %next.ptr = getelementptr inbounds i8, ptr %ptr, i32 1
  %next.len = add i32 %len, 1
  br label %loop

exit:
  ret i32 %len
}

define i32 @unsigned_flag(ptr %p) {
; CHECK-LABEL: unsigned_flag:
; CHECK: lbu
; CHECK: andi
  %b = load volatile i1, ptr %p
  %x = zext i1 %b to i32
  ret i32 %x
}
define i32 @signed_flag(ptr %p) {
; CHECK-LABEL: signed_flag:
; CHECK: lbu
; CHECK: andi
; CHECK: sub
  %b = load volatile i1, ptr %p
  %x = sext i1 %b to i32
  ret i32 %x
}
