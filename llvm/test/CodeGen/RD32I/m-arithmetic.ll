; RUN: llc -mtriple=rd32i -verify-machineinstrs < %s | FileCheck %s --check-prefixes=BASE,COMMON
; RUN: llc -mtriple=rd32i -mattr=+m -verify-machineinstrs < %s | FileCheck %s --check-prefixes=M,COMMON

define i32 @mul_word(i32 %a, i32 %b) {
; COMMON-LABEL: mul_word:
; BASE: jal r1, __mulsi3
; M: mul r3, {{r3, r4|r4, r3}}
  %product = mul i32 %a, %b
  ret i32 %product
}

define i32 @mul_high_signed(i32 %a, i32 %b) {
; COMMON-LABEL: mul_high_signed:
; BASE: jal r1, __muldi3
; M: mulh r3, {{r3, r4|r4, r3}}
  %left = sext i32 %a to i64
  %right = sext i32 %b to i64
  %product = mul i64 %left, %right
  %high = ashr i64 %product, 32
  %result = trunc i64 %high to i32
  ret i32 %result
}

define i32 @mul_high_unsigned(i32 %a, i32 %b) {
; COMMON-LABEL: mul_high_unsigned:
; BASE: jal r1, __muldi3
; M: mulhu r3, {{r3, r4|r4, r3}}
  %left = zext i32 %a to i64
  %right = zext i32 %b to i64
  %product = mul i64 %left, %right
  %high = lshr i64 %product, 32
  %result = trunc i64 %high to i32
  ret i32 %result
}

define i32 @mul_high_mixed(i32 %unsigned, i32 %signed) {
; COMMON-LABEL: mul_high_mixed:
; BASE: jal r1, __muldi3
; M: mulhsu r3, r4, r3
  %left = zext i32 %unsigned to i64
  %right = sext i32 %signed to i64
  %product = mul i64 %left, %right
  %high = lshr i64 %product, 32
  %result = trunc i64 %high to i32
  ret i32 %result
}

define i64 @mul_wide(i64 %a, i64 %b) {
; COMMON-LABEL: mul_wide:
; BASE: jal r1, __muldi3
; M-DAG: mulhu r
; M-DAG: mul r
  %product = mul i64 %a, %b
  ret i64 %product
}

define i32 @div_signed(i32 %a, i32 %b) {
; COMMON-LABEL: div_signed:
; BASE: jal r1, __divsi3
; M: div r3, r3, r4
  %quotient = sdiv i32 %a, %b
  ret i32 %quotient
}

define i32 @div_unsigned(i32 %a, i32 %b) {
; COMMON-LABEL: div_unsigned:
; BASE: jal r1, __udivsi3
; M: divu r3, r3, r4
  %quotient = udiv i32 %a, %b
  ret i32 %quotient
}

define i32 @rem_signed(i32 %a, i32 %b) {
; COMMON-LABEL: rem_signed:
; BASE: jal r1, __modsi3
; M: rem r3, r3, r4
  %remainder = srem i32 %a, %b
  ret i32 %remainder
}

define i32 @rem_unsigned(i32 %a, i32 %b) {
; COMMON-LABEL: rem_unsigned:
; BASE: jal r1, __umodsi3
; M: remu r3, r3, r4
  %remainder = urem i32 %a, %b
  ret i32 %remainder
}

define i32 @mul_enabled(i32 %a, i32 %b) #0 {
; COMMON-LABEL: mul_enabled:
; COMMON: mul r3, {{r3, r4|r4, r3}}
  %product = mul i32 %a, %b
  ret i32 %product
}

define i32 @mul_disabled(i32 %a, i32 %b) #1 {
; COMMON-LABEL: mul_disabled:
; BASE: jal r1, __mulsi3
; llc appends -mattr to existing function features, so the command line wins.
; M: mul r3, {{r3, r4|r4, r3}}
  %product = mul i32 %a, %b
  ret i32 %product
}

attributes #0 = { "target-features"="+m" }
attributes #1 = { "target-features"="-m" }
