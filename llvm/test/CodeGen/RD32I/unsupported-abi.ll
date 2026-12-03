; RUN: split-file %s %t
; RUN: not llc -mtriple=rd32i -o /dev/null %t/stack.ll 2>&1 | FileCheck %s --check-prefix=STACK
; RUN: not llc -mtriple=rd32i -o /dev/null %t/wide.ll 2>&1 | FileCheck %s --check-prefix=WIDE
; RUN: not llc -mtriple=rd32i -o /dev/null %t/byval.ll 2>&1 | FileCheck %s --check-prefix=SPECIAL
; RUN: not llc -mtriple=rd32i -o /dev/null %t/sret.ll 2>&1 | FileCheck %s --check-prefix=SPECIAL
; RUN: not llc -mtriple=rd32i -o /dev/null %t/inalloca.ll 2>&1 | FileCheck %s --check-prefix=SPECIAL
; RUN: not llc -mtriple=rd32i -o /dev/null %t/preallocated.ll 2>&1 | FileCheck %s --check-prefix=SPECIAL
; RUN: not llc -mtriple=rd32i -o /dev/null %t/varargs.ll 2>&1 | FileCheck %s --check-prefix=VARARGS
; RUN: not llc -mtriple=rd32i -o /dev/null %t/indirect-call.ll 2>&1 | FileCheck %s --check-prefix=INDIRECT
; RUN: not llc -mtriple=rd32i -o /dev/null %t/musttail.ll 2>&1 | FileCheck %s --check-prefix=MUSTTAIL
; RUN: not llc -mtriple=rd32i -o /dev/null %t/call-stack.ll 2>&1 | FileCheck %s --check-prefix=STACK
; RUN: not llc -mtriple=rd32i -o /dev/null %t/call-wide.ll 2>&1 | FileCheck %s --check-prefix=WIDE
; RUN: not llc -mtriple=rd32i -o /dev/null %t/call-byval.ll 2>&1 | FileCheck %s --check-prefix=SPECIAL
; RUN: not llc -mtriple=rd32i -o /dev/null %t/call-varargs.ll 2>&1 | FileCheck %s --check-prefix=VARARGS

; STACK: RD32I does not support stack arguments
; WIDE: RD32I supports only i32 and pointer arguments
; SPECIAL: RD32I does not support special argument passing
; VARARGS: RD32I does not support variadic functions
; INDIRECT: RD32I supports only direct function calls
; MUSTTAIL: RD32I does not support musttail calls

;--- stack.ll
define i32 @stack_arg(i32 %a, i32 %b, i32 %c, i32 %d, i32 %e,
                      i32 %f, i32 %g, i32 %h, i32 %i) {
  ret i32 %i
}

;--- wide.ll
define i32 @wide_arg(i64 %x) {
  %lo = trunc i64 %x to i32
  ret i32 %lo
}

;--- byval.ll
define ptr @byval_arg(ptr byval({ i32 }) %arg) {
  ret ptr %arg
}

;--- sret.ll
define void @sret_arg(ptr sret({ i32 }) %arg) {
  ret void
}

;--- inalloca.ll
define ptr @inalloca_arg(ptr inalloca({ i32 }) %arg) {
  ret ptr %arg
}

;--- preallocated.ll
define ptr @preallocated_arg(ptr preallocated({ i32 }) %arg) {
  ret ptr %arg
}

;--- varargs.ll
define i32 @varargs(i32 %arg, ...) {
  ret i32 %arg
}

;--- indirect-call.ll
define i32 @indirect_caller(ptr %callee, i32 %a, i32 %b) {
  %x = notail call i32 %callee(i32 %a)
  %sum = add i32 %x, %b
  ret i32 %sum
}

;--- musttail.ll
declare i32 @callee(i32)

define i32 @musttail_caller(i32 %a) {
  %x = musttail call i32 @callee(i32 %a)
  ret i32 %x
}

;--- call-stack.ll
declare void @stack_callee(i32, i32, i32, i32, i32, i32, i32, i32, i32)

define void @stack_caller(i32 %a) {
  call void @stack_callee(i32 %a, i32 %a, i32 %a, i32 %a, i32 %a,
                          i32 %a, i32 %a, i32 %a, i32 %a)
  ret void
}

;--- call-wide.ll
declare void @wide_callee(i64)

define void @wide_caller(i32 %a) {
  %wide = zext i32 %a to i64
  call void @wide_callee(i64 %wide)
  ret void
}

;--- call-byval.ll
declare void @byval_callee(ptr byval({ i32 }))

define void @byval_caller(ptr %a) {
  call void @byval_callee(ptr byval({ i32 }) %a)
  ret void
}

;--- call-varargs.ll
declare void @varargs_callee(i32, ...)

define void @varargs_caller(i32 %a) {
  call void (i32, ...) @varargs_callee(i32 %a, i32 %a)
  ret void
}
