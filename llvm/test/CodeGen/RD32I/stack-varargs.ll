; RUN: llc -mtriple=rd32i -O0 -verify-machineinstrs < %s | FileCheck %s --check-prefixes=CHECK,O0
; RUN: llc -mtriple=rd32i -O2 -verify-machineinstrs < %s | FileCheck %s --check-prefixes=CHECK,O2

declare void @llvm.va_start.p0(ptr)
declare void @llvm.va_end.p0(ptr)
declare void @llvm.va_copy.p0(ptr, ptr)

define i32 @fixed_stack(i32 %a, i32 %b, i32 %c, i32 %d, i32 %e, i32 %f,
                        i32 %g, i32 %h, ptr %base, i32 %index) {
; CHECK-LABEL: fixed_stack:
; CHECK-DAG: lw r{{[0-9]+}}, 0(r2)
; CHECK-DAG: lw r{{[0-9]+}}, 4(r2)
; CHECK: jalr r0, r1, 0
  %element = getelementptr i32, ptr %base, i32 %index
  %value = load i32, ptr %element, align 4
  ret i32 %value
}

define i32 @call_fixed_stack(ptr %base, i32 %index) {
; CHECK-LABEL: call_fixed_stack:
; CHECK: addi r2, r2, -16
; CHECK: sw r1, 12(r2)
; O0: addi [[BASE:r[0-9]+]], r2, 0
; O0-DAG: sw r3, 0([[BASE]])
; O0-DAG: sw r{{[0-9]+}}, 4([[BASE]])
; O2-DAG: addi [[BASE:r[0-9]+]], r3, 0
; O2-DAG: sw [[BASE]], 0(r2)
; O2-DAG: sw r4, 4(r2)
; CHECK: jal r1, fixed_stack
; CHECK: lw r1, 12(r2)
; CHECK-NEXT: addi r2, r2, 16
  %value = notail call i32 @fixed_stack(i32 1, i32 2, i32 3, i32 4, i32 5,
                                        i32 6, i32 7, i32 8, ptr %base,
                                        i32 %index)
  ret i32 %value
}

; With seven named words, the first va_arg comes from r10 and the second
; from the first incoming stack slot. A copy retains its own cursor.
define i32 @reg_to_stack(i32 %a, i32 %b, i32 %c, i32 %d, i32 %e, i32 %f,
                         i32 %g, ...) {
; CHECK-LABEL: reg_to_stack:
; CHECK: addi r2, r2, -[[#FRAME:]]
; CHECK-DAG: sw r10, [[#FRAME - 4]](r2)
; CHECK-DAG: addi r{{[0-9]+}}, r2, [[#FRAME - 4]]
; O0: addi r{{[0-9]+}}, r{{[0-9]+}}, 4
; O2: lw r{{[0-9]+}}, [[#FRAME]](r2)
; CHECK: addi r2, r2, [[#FRAME]]
  %ap = alloca ptr, align 4
  %copy = alloca ptr, align 4
  call void @llvm.va_start.p0(ptr %ap)
  call void @llvm.va_copy.p0(ptr %copy, ptr %ap)
  %reg = va_arg ptr %ap, i32
  %stack_ptr = va_arg ptr %ap, ptr
  %copied = va_arg ptr %copy, i32
  call void @llvm.va_end.p0(ptr %copy)
  call void @llvm.va_end.p0(ptr %ap)
  %pointee = load i32, ptr %stack_ptr, align 4
  %reg_sum = add i32 %reg, %copied
  %result = add i32 %reg_sum, %pointee
  ret i32 %result
}

define i32 @call_variadic_stack(i32 %first, ptr %second) {
; CHECK-LABEL: call_variadic_stack:
; O2-DAG: addi [[SECOND:r[0-9]+]], r4, 0
; O2-DAG: addi r10, r3, 0
; O0: addi r10, r3, 0
; O0-NEXT: addi [[VARBASE:r[0-9]+]], r2, 0
; O0-NEXT: sw r4, 0([[VARBASE]])
; O2: sw [[SECOND]], 0(r2)
; CHECK: jal r1, reg_to_stack
  %value = notail call i32 (i32, i32, i32, i32, i32, i32, i32, ...)
      @reg_to_stack(i32 1, i32 2, i32 3, i32 4, i32 5, i32 6, i32 7,
                    i32 %first, ptr %second)
  ret i32 %value
}

; The first unnamed word follows the ninth named word on the stack.
define i32 @after_named_stack_word(i32 %a, i32 %b, i32 %c, i32 %d, i32 %e,
                                   i32 %f, i32 %g, i32 %h, i32 %ninth, ...) {
; CHECK-LABEL: after_named_stack_word:
; CHECK: addi r2, r2, -[[#NAMED_FRAME:]]
; CHECK-DAG: lw r{{[0-9]+}}, [[#NAMED_FRAME]](r2)
; CHECK-DAG: addi r{{[0-9]+}}, r2, [[#NAMED_FRAME + 4]]
; CHECK: addi r2, r2, [[#NAMED_FRAME]]
  %ap = alloca ptr, align 4
  call void @llvm.va_start.p0(ptr %ap)
  %unnamed = va_arg ptr %ap, i32
  call void @llvm.va_end.p0(ptr %ap)
  %result = add i32 %ninth, %unnamed
  ret i32 %result
}
