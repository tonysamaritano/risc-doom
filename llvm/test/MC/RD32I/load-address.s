# RUN: llvm-mc -triple=rd32i -filetype=obj %s -o %t
# RUN: llvm-readobj --relocations --hex-dump=.text %t | FileCheck %s

  la r8, external + 0x800
  la r8, forward
  la r9, 0xfffff800
.set forward, 0x12345800

# CHECK:      0x0 R_RD32I_HI20 external 0x800
# CHECK-NEXT: 0x4 R_RD32I_LO12 external 0x800
# CHECK:      05040000 03040400 05643412 03040480
# CHECK-NEXT: 85040000 83840480
