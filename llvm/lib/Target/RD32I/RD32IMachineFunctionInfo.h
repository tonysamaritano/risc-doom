//===-- RD32IMachineFunctionInfo.h - RD32I function info -------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIB_TARGET_RD32I_RD32IMACHINEFUNCTIONINFO_H
#define LLVM_LIB_TARGET_RD32I_RD32IMACHINEFUNCTIONINFO_H

#include "llvm/CodeGen/MachineFunction.h"

namespace llvm {
struct RD32IMachineFunctionInfo : public MachineFunctionInfo {
  int VarArgsFrameIndex = 0;

  RD32IMachineFunctionInfo(const Function &, const TargetSubtargetInfo *) {}

  MachineFunctionInfo *
  clone(BumpPtrAllocator &, MachineFunction &DestMF,
        const DenseMap<MachineBasicBlock *, MachineBasicBlock *> &)
      const override {
    return DestMF.cloneInfo<RD32IMachineFunctionInfo>(*this);
  }
};
} // namespace llvm

#endif
