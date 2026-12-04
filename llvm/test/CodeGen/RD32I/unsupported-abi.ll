; RUN: split-file %s %t
; RUN: not llc -mtriple=rd32i -o /dev/null %t/quad.ll 2>&1 | FileCheck %s --check-prefix=SCALAR
; RUN: not llc -mtriple=rd32i -o /dev/null %t/byref.ll 2>&1 | FileCheck %s --check-prefix=SPECIAL
; RUN: not llc -mtriple=rd32i -o /dev/null %t/inalloca.ll 2>&1 | FileCheck %s --check-prefix=SPECIAL
; RUN: not llc -mtriple=rd32i -o /dev/null %t/preallocated.ll 2>&1 | FileCheck %s --check-prefix=SPECIAL
; RUN: not llc -mtriple=rd32i -o /dev/null %t/musttail.ll 2>&1 | FileCheck %s --check-prefix=MUSTTAIL
; RUN: not llc -mtriple=rd32i -o /dev/null %t/call-quad.ll 2>&1 | FileCheck %s --check-prefix=SCALAR
; RUN: not llc -mtriple=rd32i -o /dev/null %t/call-varargs-quad.ll 2>&1 | FileCheck %s --check-prefix=VARIADIC
; RUN: not llc -mtriple=rd32i -o /dev/null %t/va-arg-quad.ll 2>&1 | FileCheck %s --check-prefix=VA-ARG

; SCALAR: RD32I supports only integer, pointer, float, and double arguments
; SPECIAL: RD32I does not support special argument passing
; MUSTTAIL: RD32I does not support musttail calls
; VARIADIC: RD32I supports only i32, i64, pointer, float, and double variadic arguments
; VA-ARG: RD32I supports only i32, i64, pointer, float, and double va_arg types

;--- quad.ll
define i32 @quad_arg(fp128 %x) {
  ret i32 0
}

;--- byref.ll
define ptr @byref_arg(ptr byref({ i32 }) %arg) {
  ret ptr %arg
}

;--- inalloca.ll
define ptr @inalloca_arg(ptr inalloca({ i32 }) %arg) {
  ret ptr %arg
}

;--- preallocated.ll
define ptr @preallocated_arg(ptr preallocated({ i32 }) %arg) {
  ret ptr %arg
}

;--- musttail.ll
declare i32 @callee(i32)

define i32 @musttail_caller(i32 %a) {
  %x = musttail call i32 @callee(i32 %a)
  ret i32 %x
}

;--- call-quad.ll
declare void @quad_callee(fp128)

define void @quad_caller() {
  call void @quad_callee(fp128 0xL00000000000000003FFF000000000000)
  ret void
}

;--- call-varargs-quad.ll
declare void @varargs_callee(i32, ...)

define void @varargs_caller(i32 %a) {
  call void (i32, ...) @varargs_callee(i32 %a, fp128 0xL00000000000000003FFF000000000000)
  ret void
}

;--- va-arg-quad.ll
declare void @llvm.va_start.p0(ptr)
declare void @llvm.va_end.p0(ptr)

define void @va_arg_quad(i32 %n, ...) {
  %ap = alloca ptr, align 4
  call void @llvm.va_start.p0(ptr %ap)
  %quad = va_arg ptr %ap, fp128
  call void @llvm.va_end.p0(ptr %ap)
  ret void
}
