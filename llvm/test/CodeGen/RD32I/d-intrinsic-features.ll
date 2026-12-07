; RUN: llc -mtriple=rd32i -mattr=+dfix,+dspot,+dlbux %s -o - | FileCheck %s
; RUN: not llc -mtriple=rd32i -filetype=null %s 2>&1 | FileCheck %s --check-prefix=BASE --implicit-check-not="error:"
; RUN: not llc -mtriple=rd32i -mattr=+dfix,+dlbux -filetype=null %s 2>&1 | FileCheck %s --check-prefix=SPOT-OFF --implicit-check-not="error:"

declare i32 @llvm.rd32i.d.fixmul(i32, i32)
declare i32 @llvm.rd32i.d.fixdiv(i32, i32)
declare i32 @llvm.rd32i.d.spot(i32)
declare i32 @llvm.rd32i.d.lbux(ptr, i32)

define i32 @fixmul(i32 %a, i32 %b) {
; CHECK-LABEL: fixmul:
; CHECK: d.fixmul
; BASE: error: {{.*}}: in function @fixmul {{.*}}: llvm.rd32i.d.fixmul requires target feature 'dfix'
  %result = call i32 @llvm.rd32i.d.fixmul(i32 %a, i32 %b)
  ret i32 %result
}

define i32 @fixdiv(i32 %a, i32 %b) {
; CHECK-LABEL: fixdiv:
; CHECK: d.fixdiv
; BASE: error: {{.*}}: in function @fixdiv {{.*}}: llvm.rd32i.d.fixdiv requires target feature 'dfix'
  %result = call i32 @llvm.rd32i.d.fixdiv(i32 %a, i32 %b)
  ret i32 %result
}

define i32 @spot(i32 %xy) {
; CHECK-LABEL: spot:
; CHECK: d.spot
; BASE: error: {{.*}}: in function @spot {{.*}}: llvm.rd32i.d.spot requires target feature 'dspot'
; SPOT-OFF: error: {{.*}}: in function @spot {{.*}}: llvm.rd32i.d.spot requires target feature 'dspot'
  %result = call i32 @llvm.rd32i.d.spot(i32 %xy)
  ret i32 %result
}

define i32 @lbux(ptr %base, i32 %offset) {
; CHECK-LABEL: lbux:
; CHECK: d.lbux
; BASE: error: {{.*}}: in function @lbux {{.*}}: llvm.rd32i.d.lbux requires target feature 'dlbux'
  %result = call i32 @llvm.rd32i.d.lbux(ptr %base, i32 %offset)
  ret i32 %result
}

define i32 @spot_with_attribute(i32 %xy) "target-features"="+dspot" {
; CHECK-LABEL: spot_with_attribute:
; CHECK: d.spot
  %result = call i32 @llvm.rd32i.d.spot(i32 %xy)
  ret i32 %result
}
