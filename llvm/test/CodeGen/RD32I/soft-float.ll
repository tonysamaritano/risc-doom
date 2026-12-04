; RUN: llc -mtriple=rd32i -verify-machineinstrs < %s | FileCheck %s
; RUN: llc -mtriple=rd32i -mattr=+m -verify-machineinstrs < %s | FileCheck %s

define float @add_single(float %lhs, float %rhs) {
; CHECK-LABEL: add_single:
; CHECK: jal r1, __addsf3
  %sum = fadd float %lhs, %rhs
  ret float %sum
}

define double @divide_double(double %lhs, double %rhs) {
; CHECK-LABEL: divide_double:
; CHECK: jal r1, __divdf3
  %quotient = fdiv double %lhs, %rhs
  ret double %quotient
}

define i1 @compare_double(double %lhs, double %rhs) {
; CHECK-LABEL: compare_double:
; CHECK: jal r1, __ledf2
  %ordered = fcmp ole double %lhs, %rhs
  ret i1 %ordered
}

define i32 @convert_double(double %value) {
; CHECK-LABEL: convert_double:
; CHECK: jal r1, __fixdfsi
  %result = fptosi double %value to i32
  ret i32 %result
}
