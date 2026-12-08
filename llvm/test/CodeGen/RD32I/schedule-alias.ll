; RUN: llc -mtriple=rd32i -mattr=+dlbux -O2 -verify-machineinstrs < %s | FileCheck %s

; CHECK-LABEL: separate:
; CHECK: lbu {{.*}}, 1(r4)
; CHECK: sb {{.*}}, 0(r3)
define void @separate(ptr noalias %out, ptr %source, ptr %map) {
  %i = load i8, ptr %source
  %ix = zext i8 %i to i32
  %a = getelementptr i8, ptr %map, i32 %ix
  %c = load i8, ptr %a
  store i8 %c, ptr %out
  %src2 = getelementptr i8, ptr %source, i32 1
  %j = load i8, ptr %src2
  %jx = zext i8 %j to i32
  %b = getelementptr i8, ptr %map, i32 %jx
  %v = load i8, ptr %b
  %dst2 = getelementptr i8, ptr %out, i32 1
  store i8 %v, ptr %dst2
  ret void
}

; CHECK-LABEL: may_alias:
; CHECK: sb {{.*}}, 0(r3)
; CHECK: lbu {{.*}}, 1(r4)
define void @may_alias(ptr %out, ptr %source, ptr %map) {
  %i = load i8, ptr %source
  %ix = zext i8 %i to i32
  %a = getelementptr i8, ptr %map, i32 %ix
  %c = load i8, ptr %a
  store i8 %c, ptr %out
  %src2 = getelementptr i8, ptr %source, i32 1
  %j = load i8, ptr %src2
  %jx = zext i8 %j to i32
  %b = getelementptr i8, ptr %map, i32 %jx
  %v = load i8, ptr %b
  %dst2 = getelementptr i8, ptr %out, i32 1
  store i8 %v, ptr %dst2
  ret void
}
