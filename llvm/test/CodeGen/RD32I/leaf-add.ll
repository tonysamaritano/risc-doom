; RUN: llc -mtriple=rd32i -O0 -verify-machineinstrs < %s | FileCheck %s
; RUN: llc -mtriple=rd32i -O2 -verify-machineinstrs < %s | FileCheck %s
; RUN: llc -mtriple=rd32i -O2 -filetype=obj < %s -o %t
; RUN: llvm-readobj --sections --hex-dump=.text %t | FileCheck %s --check-prefix=OBJ

define i32 @leaf_add(i32 %lhs, i32 %rhs) {
; CHECK-LABEL: leaf_add:
; CHECK: add r3, {{r3, r4|r4, r3}}
; CHECK-NEXT: jalr r0, r1, 0
  %sum = add i32 %lhs, %rhs
  ret i32 %sum
}

; OBJ: Format: elf32-rd32i
; OBJ: Name: .text
; OBJ: Size: 8{{$}}
; OBJ: Hex dump of section '.text':
; OBJ-NEXT: 0x00000000 {{81814100|81013200}} 11800000
