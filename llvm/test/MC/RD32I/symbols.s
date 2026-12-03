# RUN: llvm-mc -triple=rd32i -filetype=obj %s -o %t
# RUN: llvm-readobj --file-headers --relocations --hex-dump=.text %t | FileCheck %s

.text
start:
    jal r1, end
    bne r3, r0, start
end:
    jal r0, end
    jal r1, external+4
    beq r0, r0, external
    .long external+8

# CHECK: Class: 32-bit
# CHECK: DataEncoding: LittleEndian
# CHECK: Type: Relocatable
# CHECK: Machine: EM_RD32I
# CHECK: Relocations [
# CHECK: .rela.text {
# CHECK-NEXT: 0xC R_RD32I_JAL external 0x4
# CHECK-NEXT: 0x10 R_RD32I_BRANCH external 0x0
# CHECK-NEXT: 0x14 R_RD32I_32 external 0x8
# CHECK-NEXT: }
# CHECK: 8f400000 0d9f01fe 0f000000
