; RUN: llc -mtriple=rd32i -O0 -verify-machineinstrs < %s | FileCheck %s
; RUN: llc -mtriple=rd32i -O2 -verify-machineinstrs < %s | FileCheck %s
; RUN: llc -mtriple=rd32i -O0 -verify-machineinstrs -filetype=obj < %s -o /dev/null
; RUN: llc -mtriple=rd32i -O2 -verify-machineinstrs -filetype=obj < %s -o /dev/null

define void @word_offsets(ptr %src, ptr %dst) {
; CHECK-LABEL: word_offsets:
; CHECK: lw [[WORD:r[0-9]+]], -2048({{r[0-9]+}})
; CHECK: sw [[WORD]], 2044({{r[0-9]+}})
; CHECK: sw [[WORD]], 0({{r[0-9]+}})
  %from = getelementptr i32, ptr %src, i32 -512
  %near = getelementptr i32, ptr %dst, i32 511
  %far = getelementptr i32, ptr %dst, i32 512
  %value = load volatile i32, ptr %from, align 4
  store volatile i32 %value, ptr %near, align 4
  store volatile i32 %value, ptr %far, align 4
  ret void
}

define void @copy_until_zero(ptr %src, ptr %dst) {
; CHECK-LABEL: copy_until_zero:
; CHECK-DAG: lw {{r[0-9]+}}, 0({{r[0-9]+}})
; CHECK-DAG: b{{eq|ne}} {{.*}}.LBB
; CHECK-DAG: sw {{r[0-9]+}}, 0({{r[0-9]+}})
; CHECK-DAG: addi {{r[0-9]+}}, {{r[0-9]+}}, 4
; CHECK-DAG: jalr r0, r1, 0
entry:
  br label %loop

loop:
  %from = phi ptr [ %src, %entry ], [ %next.from, %copy ]
  %to = phi ptr [ %dst, %entry ], [ %next.to, %copy ]
  %value = load i32, ptr %from, align 4
  %done = icmp eq i32 %value, 0
  br i1 %done, label %exit, label %copy

copy:
  store i32 %value, ptr %to, align 4
  %next.from = getelementptr inbounds i32, ptr %from, i32 1
  %next.to = getelementptr inbounds i32, ptr %to, i32 1
  br label %loop

exit:
  ret void
}

declare void @on_true()
declare void @on_false()

; Use two distinct successors so the comparison stays in control flow.
define void @branch_signed(i32 %lhs, i32 %rhs) {
; CHECK-LABEL: branch_signed:
; CHECK: b{{lt|ge}} {{r[0-9]+}}, {{r[0-9]+}}, .LBB
  %cond = icmp sgt i32 %lhs, %rhs
  br i1 %cond, label %yes, label %no

yes:
  call void @on_true()
  ret void

no:
  call void @on_false()
  ret void
}

define void @branch_unsigned(i32 %lhs, i32 %rhs) {
; CHECK-LABEL: branch_unsigned:
; CHECK: b{{lt|ge}}u {{r[0-9]+}}, {{r[0-9]+}}, .LBB
  %cond = icmp ule i32 %lhs, %rhs
  br i1 %cond, label %yes, label %no

yes:
  call void @on_true()
  ret void

no:
  call void @on_false()
  ret void
}
