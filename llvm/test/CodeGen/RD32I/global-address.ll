; RUN: llc -mtriple=rd32i -O0 -verify-machineinstrs < %s | FileCheck %s
; RUN: llc -mtriple=rd32i -O2 -verify-machineinstrs < %s | FileCheck %s
; RUN: llc -mtriple=rd32i -O2 -filetype=obj < %s -o %t.direct.o
; RUN: llc -mtriple=rd32i -O2 < %s | llvm-mc -triple=rd32i -filetype=obj -o %t.asm.o
; RUN: llvm-readobj --relocations %t.direct.o | FileCheck %s --check-prefix=OBJ
; RUN: llvm-readobj --relocations %t.asm.o | FileCheck %s --check-prefix=OBJ

@message = private unnamed_addr constant [6 x i8] c"hello\00", align 1
@buffer = external dso_local global [4096 x i8], align 1
@value = external global i32, align 4

define ptr @get_message() {
; CHECK-LABEL: get_message:
; CHECK: la r3, .Lmessage
  ret ptr @message
}

define ptr @get_buffer_element() {
; CHECK-LABEL: get_buffer_element:
; CHECK: la r3, buffer+2051
  ret ptr getelementptr inbounds ([4096 x i8], ptr @buffer, i32 0, i32 2051)
}

define i32 @read_value() {
; CHECK-LABEL: read_value:
; CHECK: la [[ADDR:r[0-9]+]], value
; CHECK-NEXT: lw r3, 0([[ADDR]])
  %result = load i32, ptr @value, align 4
  ret i32 %result
}

; OBJ:      R_RD32I_HI20 {{.+}} 0x0
; OBJ-NEXT: R_RD32I_LO12 {{.+}} 0x0
; OBJ-NEXT: R_RD32I_HI20 buffer 0x803
; OBJ-NEXT: R_RD32I_LO12 buffer 0x803
; OBJ-NEXT: R_RD32I_HI20 value 0x0
; OBJ-NEXT: R_RD32I_LO12 value 0x0
