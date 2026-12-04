//===-- RD32ICallingConv.td - RISC-DOOM calling convention ---*- tablegen -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

def CC_RD32I : CallingConv<[
  // The DAG softens f32 to i32 and splits i64 and softened f64 into two
  // words, including a split between R10 and the first stack slot.
  CCIfType<[i32], CCAssignToReg<[R3, R4, R5, R6, R7, R8, R9, R10]>>,
  CCIfType<[i32], CCAssignToStack<4, 4>>
]>;

def RetCC_RD32I : CallingConv<[
  CCIfType<[i32], CCAssignToReg<[R3, R4]>>
]>;

def CSR_RD32I : CalleeSavedRegs<(add (sequence "R%u", 20, 31))> {
  let OtherPreserved = (add R0, R2);
}

// A function that overwrites the incoming link saves it in its own frame.
def CSR_RD32I_SaveLink : CalleeSavedRegs<(add R1, CSR_RD32I)>;
