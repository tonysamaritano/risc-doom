; RUN: llc -mtriple=rd32i -O0 -verify-machineinstrs -stop-after=prolog-epilog < %s | FileCheck %s
; RUN: llc -mtriple=rd32i -O2 -verify-machineinstrs -stop-after=prolog-epilog < %s | FileCheck %s
; RUN: llc -mtriple=rd32i -O0 -filetype=obj < %s -o /dev/null
; RUN: llc -mtriple=rd32i -O2 -filetype=obj < %s -o /dev/null

declare i32 @source(i32)
declare void @clobber()
declare i32 @consume_first(i32, i32, i32, i32, i32, i32, i32, i32)
declare i32 @consume_rest(i32, i32, i32, i32, i32)

; Thirteen distinct results stay live across the call to clobber.
; Only twelve callee-saved registers are available, so both allocators spill.
define i32 @spill_across_calls(i32 %seed) {
; CHECK-LABEL: name: spill_across_calls
; CHECK: stack:
; CHECK: id: [[SLOT:[0-9]+]], name: '', type: spill-slot, offset: {{-[0-9]+}}, size: 4, alignment: 4,
; CHECK-NEXT: stack-id: default, callee-saved-register: ''
; CHECK: SW {{.*}}$r2, [[OFFSET:[0-9]+]] :: (store (s32) into %stack.[[SLOT]])
; CHECK: LW $r2, [[OFFSET]] :: (load (s32) from %stack.[[SLOT]])
  %a0 = call i32 @source(i32 %seed)
  %a1 = call i32 @source(i32 %seed)
  %a2 = call i32 @source(i32 %seed)
  %a3 = call i32 @source(i32 %seed)
  %a4 = call i32 @source(i32 %seed)
  %a5 = call i32 @source(i32 %seed)
  %a6 = call i32 @source(i32 %seed)
  %a7 = call i32 @source(i32 %seed)
  %a8 = call i32 @source(i32 %seed)
  %a9 = call i32 @source(i32 %seed)
  %a10 = call i32 @source(i32 %seed)
  %a11 = call i32 @source(i32 %seed)
  %a12 = call i32 @source(i32 %seed)
  call void @clobber()
  %first = call i32 @consume_first(i32 %a0, i32 %a1, i32 %a2, i32 %a3,
                                    i32 %a4, i32 %a5, i32 %a6, i32 %a7)
  %rest = call i32 @consume_rest(i32 %a8, i32 %a9, i32 %a10, i32 %a11, i32 %a12)
  %sum = add i32 %first, %rest
  ret i32 %sum
}
