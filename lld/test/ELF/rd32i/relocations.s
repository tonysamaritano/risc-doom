# REQUIRES: rd32i
# RUN: llvm-mc -triple=rd32i -filetype=obj %s -o %t.o
# RUN: ld.lld -r %t.o -o %t.partial.o
# RUN: llvm-readobj -r %t.partial.o | FileCheck %s --check-prefix=RELA
# RUN: ld.lld --image-base=0 -Ttext=0 --defsym=b=4094 --defsym=j=0xfff00004 --defsym=d=0x12345678 %t.partial.o -o %t
# RUN: llvm-readobj --file-header --hex-dump=.text %t | FileCheck %s
# RUN: ld.lld -m elf32rd32i --image-base=0 -Ttext=0 --defsym=b=0xfffff000 --defsym=j=0x100002 --defsym=d=0 %t.o -o %t
# RUN: llvm-readobj --hex-dump=.text %t | FileCheck %s --check-prefix=REVERSE
# RUN: not ld.lld --image-base=0 -Ttext=0 --defsym=b=4096 --defsym=j=0x100004 --defsym=d=0 %t.o -o %t 2>&1 | FileCheck %s --check-prefix=RANGE
# RUN: not ld.lld --image-base=0 -Ttext=0 --defsym=b=3 --defsym=j=5 --defsym=d=0 %t.o -o %t 2>&1 | FileCheck %s --check-prefix=ALIGN
# RUN: not ld.lld --image-base=0 -Ttext=0 %t.o -o %t 2>&1 | FileCheck %s --check-prefix=UNDEF

.globl _start
_start:
    beq r1, r2, b
    jal r1, j
    .long d+8
    .long d-.

# RELA: .rela.text {
# RELA-NEXT: 0x0 R_RD32I_BRANCH b 0x0
# RELA-NEXT: 0x4 R_RD32I_JAL j 0x0
# RELA-NEXT: 0x8 R_RD32I_32 d 0x8
# RELA-NEXT: 0xC R_RD32I_32_PCREL d 0x0
# CHECK: Type: Executable
# CHECK: Machine: EM_RD32I
# CHECK: Entry: 0x0
# CHECK: 8d8f207e 8f000080 80563412 6c563412
# REVERSE: 0d802080 8ff0ff7f 08000000 f4ffffff
# RANGE-DAG: relocation R_RD32I_BRANCH out of range
# RANGE-DAG: relocation R_RD32I_JAL out of range
# ALIGN-DAG: improper alignment for relocation R_RD32I_BRANCH
# ALIGN-DAG: improper alignment for relocation R_RD32I_JAL
# UNDEF: undefined symbol: b
