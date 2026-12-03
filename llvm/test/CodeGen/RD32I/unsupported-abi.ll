; RUN: split-file %s %t
; RUN: not llc -mtriple=rd32i -o /dev/null %t/stack.ll 2>&1 | FileCheck %s --check-prefix=STACK
; RUN: not llc -mtriple=rd32i -o /dev/null %t/wide.ll 2>&1 | FileCheck %s --check-prefix=WIDE
; RUN: not llc -mtriple=rd32i -o /dev/null %t/byval.ll 2>&1 | FileCheck %s --check-prefix=SPECIAL
; RUN: not llc -mtriple=rd32i -o /dev/null %t/sret.ll 2>&1 | FileCheck %s --check-prefix=SPECIAL
; RUN: not llc -mtriple=rd32i -o /dev/null %t/inalloca.ll 2>&1 | FileCheck %s --check-prefix=SPECIAL
; RUN: not llc -mtriple=rd32i -o /dev/null %t/preallocated.ll 2>&1 | FileCheck %s --check-prefix=SPECIAL
; RUN: not llc -mtriple=rd32i -o /dev/null %t/varargs.ll 2>&1 | FileCheck %s --check-prefix=VARARGS
; RUN: not llc -mtriple=rd32i -o /dev/null %t/call.ll 2>&1 | FileCheck %s --check-prefix=CALL

; STACK: RD32I does not support stack arguments
; WIDE: RD32I supports only i32 and pointer arguments
; SPECIAL: RD32I does not support special argument passing
; VARARGS: RD32I does not support variadic functions
; CALL: RD32I does not support function calls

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

;--- call.ll
declare i32 @callee(i32)

define i32 @caller(i32 %a, i32 %b) {
  %x = notail call i32 @callee(i32 %a)
  %sum = add i32 %x, %b
  ret i32 %sum
}
