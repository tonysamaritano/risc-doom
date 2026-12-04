; RUN: llc -mtriple=rd32i -verify-machineinstrs < %s | FileCheck %s

define i32 @choose(i32 %a, i32 %b, i32 %x, i32 %y) {
; CHECK-LABEL: choose:
; CHECK: sltu
  %c = icmp ult i32 %a, %b
  %v = select i1 %c, i32 %x, i32 %y
  ret i32 %v
}

define i32 @narrow(ptr %bytes, ptr %halves, i32 %v) {
; CHECK-LABEL: narrow:
; CHECK: sb
; CHECK: sh
; CHECK: lhu
  %byte = trunc i32 %v to i8
  %half = trunc i32 %v to i16
  store volatile i8 %byte, ptr %bytes
  store volatile i16 %half, ptr %halves, align 2
  %read = load volatile i16, ptr %halves, align 2
  %extended = zext i16 %read to i32
  ret i32 %extended
}
