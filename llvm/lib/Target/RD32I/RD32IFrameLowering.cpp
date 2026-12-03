//===-- RD32IFrameLowering.cpp - RD32I stack frames ---------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "RD32IFrameLowering.h"
#include "llvm/CodeGen/MachineFrameInfo.h"
#include "llvm/CodeGen/MachineFunction.h"
#include "llvm/Support/ErrorHandling.h"
#include "llvm/Target/TargetMachine.h"

using namespace llvm;

void RD32IFrameLowering::emitPrologue(MachineFunction &MF,
                                      MachineBasicBlock &) const {
  const MachineFrameInfo &MFI = MF.getFrameInfo();
  if (MFI.getStackSize() != 0 || MFI.hasVarSizedObjects() ||
      MF.getTarget().Options.DisableFramePointerElim(MF))
    reportFatalUsageError("RD32I does not support stack frames");
}

void RD32IFrameLowering::emitEpilogue(MachineFunction &,
                                      MachineBasicBlock &) const {}

bool RD32IFrameLowering::hasFPImpl(const MachineFunction &) const {
  return false;
}
