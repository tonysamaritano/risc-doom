; RUN: llc -mtriple=rd32i -O2 -verify-machineinstrs < %s | FileCheck %s

declare void @llvm.va_start.p0(ptr)
declare void @llvm.va_end.p0(ptr)

; The final saved register precedes the first incoming stack slot, so the
; two halves of the i64 are contiguous even when the call splits them.
define i64 @read_wide_vararg(ptr %result, i32 %a, i32 %b, i32 %c, i32 %d,
                            i32 %e, i32 %f, ...) {
; CHECK-LABEL: read_wide_vararg:
; CHECK: addi r2, r2, -[[#FRAME:]]
; CHECK-DAG: addi [[RESULT:r[0-9]+]], r3, 0
; CHECK-DAG: sw r10, [[#FRAME - 4]](r2)
; CHECK-DAG: lw r4, [[#FRAME]](r2)
; CHECK-DAG: lw [[NEXT:r[0-9]+]], [[#FRAME + 4]](r2)
; CHECK-DAG: sw [[NEXT]], 0([[RESULT]])
; CHECK-DAG: addi r3, r10, 0
  %args = alloca ptr, align 4
  call void @llvm.va_start.p0(ptr %args)
  %value = va_arg ptr %args, i64
  %following = va_arg ptr %args, i32
  call void @llvm.va_end.p0(ptr %args)
  store i32 %following, ptr %result, align 4
  ret i64 %value
}

define i64 @call_wide_vararg(ptr %result, i64 %value, i32 %following) {
; CHECK-LABEL: call_wide_vararg:
; CHECK-DAG: addi r10, r4, 0
; CHECK-DAG: addi [[HIGH:r[0-9]+]], r5, 0
; CHECK-DAG: sw [[HIGH]], 0(r2)
; CHECK-DAG: sw r6, 4(r2)
; CHECK: jal r1, read_wide_vararg
  %returned = notail call i64 (ptr, i32, i32, i32, i32, i32, i32, ...)
      @read_wide_vararg(ptr %result, i32 1, i32 2, i32 3, i32 4, i32 5,
                        i32 6, i64 %value, i32 %following)
  ret i64 %returned
}

%pair = type { i32, i32 }

define void @update_pair(ptr sret(%pair) align 4 %result,
                         ptr byval(%pair) align 4 %pair) {
; CHECK-LABEL: update_pair:
; CHECK: sw r0, 0(r4)
; CHECK-DAG: sw r{{[0-9]+}}, 0(r3)
; CHECK-DAG: sw r{{[0-9]+}}, 4(r3)
  %second = getelementptr %pair, ptr %pair, i32 0, i32 1
  %a = load i32, ptr %pair, align 4
  %b = load i32, ptr %second, align 4
  store i32 0, ptr %pair, align 4
  %out_second = getelementptr %pair, ptr %result, i32 0, i32 1
  store i32 %b, ptr %result, align 4
  store i32 %a, ptr %out_second, align 4
  ret void
}

define void @call_update_pair(ptr %result, ptr %pair) {
; CHECK-LABEL: call_update_pair:
; CHECK: lw [[HI:r[0-9]+]], 4(r4)
; CHECK: sw [[HI]], [[#COPY_HIGH:]](r2)
; CHECK: lw [[LO:r[0-9]+]], 0(r4)
; CHECK: sw [[LO]], [[#COPY_HIGH - 4]](r2)
; CHECK: addi r4, r2, [[#COPY_HIGH - 4]]
; CHECK: jal r1, update_pair
  call void @update_pair(ptr sret(%pair) align 4 %result,
                         ptr byval(%pair) align 4 %pair)
  ret void
}

define internal fastcc signext i8 @invert_byte(i8 signext %byte) {
; CHECK-LABEL: invert_byte:
; CHECK: xori r3, r3, -1
  %inverted = xor i8 %byte, -1
  ret i8 %inverted
}

define i32 @call_invert_byte(i32 %word) {
; CHECK-LABEL: call_invert_byte:
; CHECK: slli r3, r3, 24
; CHECK: srai r3, r3, 24
; CHECK: jal r1, invert_byte
  %byte = trunc i32 %word to i8
  %inverted = call fastcc signext i8 @invert_byte(i8 signext %byte)
  %result = sext i8 %inverted to i32
  ret i32 %result
}

define i32 @expand_boolean_mask(i1 zeroext %enabled) {
; CHECK-LABEL: expand_boolean_mask:
; CHECK: sub r3, r0, r3
  %mask = sext i1 %enabled to i32
  ret i32 %mask
}
