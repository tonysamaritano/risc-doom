//===-- RD32IRegisterInfo.cpp - RD32I registers -------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "RD32IRegisterInfo.h"
#include "MCTargetDesc/RD32IMCTargetDesc.h"
#include "RD32IFrameLowering.h"
#include "llvm/ADT/BitVector.h"
#include "llvm/Support/ErrorHandling.h"

#define GET_REGINFO_TARGET_DESC
#include "RD32IGenRegisterInfo.inc"

using namespace llvm;

RD32IRegisterInfo::RD32IRegisterInfo() : RD32IGenRegisterInfo(RD32I::R1) {}

const MCPhysReg *
RD32IRegisterInfo::getCalleeSavedRegs(const MachineFunction *) const {
  return CSR_RD32I_SaveList;
}

const uint32_t *RD32IRegisterInfo::getCallPreservedMask(const MachineFunction &,
                                                        CallingConv::ID) const {
  return CSR_RD32I_RegMask;
}

BitVector RD32IRegisterInfo::getReservedRegs(const MachineFunction &) const {
  BitVector Reserved(getNumRegs());
  Reserved.set(RD32I::R0);
  Reserved.set(RD32I::R1);
  Reserved.set(RD32I::R2);
  return Reserved;
}

const TargetRegisterClass *
RD32IRegisterInfo::getPointerRegClass(unsigned) const {
  return &RD32I::GPRRegClass;
}

bool RD32IRegisterInfo::eliminateFrameIndex(MachineBasicBlock::iterator, int,
                                            unsigned, RegScavenger *) const {
  reportFatalUsageError("RD32I does not support frame indices");
}

Register RD32IRegisterInfo::getFrameRegister(const MachineFunction &) const {
  return RD32I::R2;
}
