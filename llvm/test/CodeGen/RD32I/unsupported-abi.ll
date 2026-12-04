; RUN: split-file %s %t
; RUN: not llc -mtriple=rd32i -o /dev/null %t/float.ll 2>&1 | FileCheck %s --check-prefix=SCALAR
; RUN: not llc -mtriple=rd32i -o /dev/null %t/byref.ll 2>&1 | FileCheck %s --check-prefix=SPECIAL
; RUN: not llc -mtriple=rd32i -o /dev/null %t/inalloca.ll 2>&1 | FileCheck %s --check-prefix=SPECIAL
; RUN: not llc -mtriple=rd32i -o /dev/null %t/preallocated.ll 2>&1 | FileCheck %s --check-prefix=SPECIAL
; RUN: not llc -mtriple=rd32i -o /dev/null %t/musttail.ll 2>&1 | FileCheck %s --check-prefix=MUSTTAIL
; RUN: not llc -mtriple=rd32i -o /dev/null %t/call-float.ll 2>&1 | FileCheck %s --check-prefix=SCALAR
; RUN: not llc -mtriple=rd32i -o /dev/null %t/call-varargs-float.ll 2>&1 | FileCheck %s --check-prefix=VARIADIC
; RUN: not llc -mtriple=rd32i -o /dev/null %t/va-arg-float.ll 2>&1 | FileCheck %s --check-prefix=VA-ARG

; SCALAR: RD32I supports only integer and pointer arguments
; SPECIAL: RD32I does not support special argument passing
; MUSTTAIL: RD32I does not support musttail calls
; VARIADIC: RD32I supports only i32, i64, and pointer variadic arguments
; VA-ARG: RD32I supports only i32, i64, and pointer va_arg types

;--- float.ll
define i32 @float_arg(double %x) {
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

;--- call-float.ll
declare void @float_callee(double)

define void @float_caller() {
  call void @float_callee(double 1.0)
  ret void
}

;--- call-varargs-float.ll
declare void @varargs_callee(i32, ...)

define void @varargs_caller(i32 %a) {
  call void (i32, ...) @varargs_callee(i32 %a, double 1.0)
  ret void
}

;--- va-arg-float.ll
declare void @llvm.va_start.p0(ptr)
declare void @llvm.va_end.p0(ptr)

define void @va_arg_float(i32 %n, ...) {
  %ap = alloca ptr, align 4
  call void @llvm.va_start.p0(ptr %ap)
  %float = va_arg ptr %ap, double
  call void @llvm.va_end.p0(ptr %ap)
  ret void
}
