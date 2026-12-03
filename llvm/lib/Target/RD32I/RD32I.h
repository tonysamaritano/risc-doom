//===-- RD32I.h - RD32I target interface ----------------------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIB_TARGET_RD32I_RD32I_H
#define LLVM_LIB_TARGET_RD32I_RD32I_H

#include "llvm/Support/CodeGen.h"

namespace llvm {
class FunctionPass;
class PassRegistry;
class RD32ITargetMachine;

FunctionPass *createRD32IISelDag(RD32ITargetMachine &TM,
                                 CodeGenOptLevel OptLevel);
void initializeRD32IAsmPrinterPass(PassRegistry &PR);
void initializeRD32IDAGToDAGISelLegacyPass(PassRegistry &PR);
} // namespace llvm

#endif
