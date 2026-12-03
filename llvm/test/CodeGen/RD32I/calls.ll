; RUN: llc -mtriple=rd32i -O0 -verify-machineinstrs < %s | FileCheck %s
; RUN: llc -mtriple=rd32i -O2 -verify-machineinstrs < %s | FileCheck %s
; RUN: llc -mtriple=rd32i -O2 -filetype=obj < %s -o %t
; RUN: llvm-readobj --relocations %t | FileCheck %s --check-prefix=OBJ

declare i32 @callee(i32, i32)
declare void @probe()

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

; OBJ:      R_RD32I_JAL callee 0x0
; OBJ-NEXT: R_RD32I_JAL probe 0x0
; OBJ-NEXT: R_RD32I_JAL callee 0x0
