# REQUIRES: rd32i
# RUN: split-file %s %t
# RUN: llvm-mc -triple=rd32i -filetype=obj %t/text.s -o %t/text.o
# RUN: llvm-mc -triple=rd32i -filetype=obj %t/data.s -o %t/data.o
# RUN: ld.lld -r %t/text.o %t/data.o -o %t/partial.o
# RUN: ld.lld --image-base=0 -Ttext=0 -Tdata=0x10000800 --defsym=ceiling=0xffffffff %t/partial.o -o %t/exe
# RUN: llvm-readobj --hex-dump=.text %t/exe | FileCheck %s

#--- text.s
.globl _start
_start:
  la r3, word - 1
  la r4, word
  la r5, word + 4
  la r6, ceiling + 2

# CHECK:      85010010 8381f17f 05120010 03020280
# CHECK-NEXT: 85120010 83824280 05030000 03031300

#--- data.s
.data
.globl word
word:
  .long 0
