//===-- RD32ITargetInfo.cpp - RD32I Target Implementation
//------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "TargetInfo/RD32ITargetInfo.h"
#include "llvm/MC/TargetRegistry.h"
#include "llvm/Support/Compiler.h"

using namespace llvm;

Target &llvm::getTheRD32ITarget() {
  static Target TheRD32ITarget;
  return TheRD32ITarget;
}

extern "C" LLVM_ABI LLVM_EXTERNAL_VISIBILITY void
LLVMInitializeRD32ITargetInfo() {
  RegisterTarget<Triple::rd32i> X(getTheRD32ITarget(), "rd32i",
                                  "RISC-DOOM 32-bit base ISA", "RD32I");
}

// RD32I currently registers only MC components.
extern "C" LLVM_ABI LLVM_EXTERNAL_VISIBILITY void LLVMInitializeRD32ITarget() {}
