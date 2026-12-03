//===-- RD32ICallingConv.td - RISC-DOOM calling convention ---*- tablegen -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

def CC_RD32I : CallingConv<[
  CCIfType<[i32], CCAssignToReg<[R3, R4, R5, R6, R7, R8, R9, R10]>>,
  CCIfType<[i32], CCAssignToStack<4, 4>>
]>;

def RetCC_RD32I : CallingConv<[
  CCIfType<[i32], CCAssignToReg<[R3]>>
]>;

def CSR_RD32I : CalleeSavedRegs<(add (sequence "R%u", 20, 31))>;
