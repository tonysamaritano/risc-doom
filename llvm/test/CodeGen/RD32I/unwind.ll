; RUN: llc -mtriple=rd32i -O2 -verify-machineinstrs -filetype=obj < %s -o %t
; RUN: llvm-readobj --unwind --relocations %t | FileCheck %s

declare i32 @callee(i32)

define i32 @call_with_unwind(i32 %arg) uwtable {
  %result = notail call i32 @callee(i32 %arg)
  ret i32 %result
}

; CHECK:      .rela.eh_frame {
; CHECK-NEXT:   0x{{[0-9A-F]+}} R_RD32I_32_PCREL .text 0x0
; CHECK:      CIE length=
; CHECK:      return_address_register: 1
; CHECK:      DW_CFA_def_cfa: reg2 +0
; CHECK:      FDE length=
; CHECK:      address_range: 0x18
; CHECK:      DW_CFA_advance_loc: 4
; CHECK-NEXT: DW_CFA_def_cfa_offset: +16
; CHECK-NEXT: DW_CFA_advance_loc: 4
; CHECK-NEXT: DW_CFA_offset: reg1 -4
; CHECK-NEXT: DW_CFA_advance_loc: 8
; CHECK-NEXT: DW_CFA_restore: reg1
; CHECK-NEXT: DW_CFA_advance_loc: 4
; CHECK-NEXT: DW_CFA_def_cfa_offset: +0
