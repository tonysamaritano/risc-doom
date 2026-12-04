; RUN: llc -mtriple=rd32i -O0 -verify-machineinstrs < %s | FileCheck %s
; RUN: llc -mtriple=rd32i -O2 -verify-machineinstrs < %s | FileCheck %s
; RUN: llc -mtriple=rd32i -O2 -filetype=obj < %s -o %t
; RUN: llvm-readobj --relocations %t | FileCheck %s --check-prefix=OBJ

declare i32 @callee(i32, i32)
declare void @probe()
declare void @llvm.memcpy.p0.p0.i32(ptr, ptr, i32, i1 immarg)
declare void @llvm.memset.p0.i32(ptr, i8, i32, i1 immarg)

define i32 @call_twice(i32 %a, i32 %b) {
; CHECK-LABEL: call_twice:
; CHECK: addi r2, r2, -[[FRAME:16|32|48|64]]{{$}}
; CHECK: sw r1, [[RA:[0-9]+]](r2)
; CHECK: jal r1, callee
; CHECK: jal r1, probe
; CHECK: jal r1, callee
; CHECK: lw r1, [[RA]](r2)
; CHECK: addi r2, r2, [[FRAME]]{{$}}
; CHECK-NEXT: jalr r0, r1, 0
  %partial = notail call i32 @callee(i32 %a, i32 %b)
  call void @probe()
  %result = notail call i32 @callee(i32 %partial, i32 %b)
  ret i32 %result
}

define i32 @indirect_caller(ptr %callee, i32 %a, i32 %b) {
; CHECK-LABEL: indirect_caller:
; CHECK: sw r1, [[CALLBACK_RA:[0-9]+]](r2)
; CHECK: jalr r1, r{{[0-9]+}}, 0
; CHECK: lw r1, [[CALLBACK_RA]](r2)
; CHECK: jalr r0, r1, 0
  %x = notail call i32 %callee(i32 %a)
  %sum = add i32 %x, %b
  ret i32 %sum
}

define void @copy_bytes(ptr %dest, ptr %source, i32 %size) {
; CHECK-LABEL: copy_bytes:
; CHECK: jal r1, memcpy
; CHECK: jalr r0, r1, 0
  call void @llvm.memcpy.p0.p0.i32(ptr %dest, ptr %source, i32 %size, i1 false)
  ret void
}

define void @fill_bytes(ptr %dest) {
; CHECK-LABEL: fill_bytes:
; CHECK: jal r1, memset
; CHECK: jalr r0, r1, 0
  call void @llvm.memset.p0.i32(ptr %dest, i8 -1, i32 1024, i1 false)
  ret void
}

define i32 @multiply_words(i32 %a, i32 %b) {
; CHECK-LABEL: multiply_words:
; CHECK: jal r1, __mulsi3
  %product = mul i32 %a, %b
  ret i32 %product
}

define i32 @divide_words(i32 %a, i32 %b) {
; CHECK-LABEL: divide_words:
; CHECK: jal r1, __divsi3
  %quotient = sdiv i32 %a, %b
  ret i32 %quotient
}

define i64 @remainder_wide(i64 %a, i64 %b) {
; CHECK-LABEL: remainder_wide:
; CHECK: jal r1, __umoddi3
  %remainder = urem i64 %a, %b
  ret i64 %remainder
}

; OBJ:      R_RD32I_JAL callee 0x0
; OBJ-NEXT: R_RD32I_JAL probe 0x0
; OBJ-NEXT: R_RD32I_JAL callee 0x0
; OBJ-NEXT: R_RD32I_JAL memcpy 0x0
; OBJ-NEXT: R_RD32I_JAL memset 0x0
; OBJ-NEXT: R_RD32I_JAL __mulsi3 0x0
; OBJ-NEXT: R_RD32I_JAL __divsi3 0x0
; OBJ-NEXT: R_RD32I_JAL __umoddi3 0x0
