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
#include "llvm/CodeGen/MachineFunction.h"
#include "llvm/CodeGen/TargetSubtargetInfo.h"
#include "llvm/Support/ErrorHandling.h"
#include "llvm/Support/MathExtras.h"
#include "llvm/Target/TargetMachine.h"

#define GET_REGINFO_TARGET_DESC
#include "RD32IGenRegisterInfo.inc"

using namespace llvm;

RD32IRegisterInfo::RD32IRegisterInfo() : RD32IGenRegisterInfo(RD32I::R1) {}

const MCPhysReg *
RD32IRegisterInfo::getCalleeSavedRegs(const MachineFunction *) const {
  return CSR_RD32I_SaveLink_SaveList;
}

const uint32_t *RD32IRegisterInfo::getCallPreservedMask(const MachineFunction &,
                                                        CallingConv::ID) const {
  return CSR_RD32I_RegMask;
}

BitVector RD32IRegisterInfo::getReservedRegs(const MachineFunction &MF) const {
  BitVector Reserved(getNumRegs());
  Reserved.set(RD32I::R0);
  Reserved.set(RD32I::R1);
  Reserved.set(RD32I::R2);
  if (MF.getTarget().Options.FramePointerIsReserved(MF))
    Reserved.set(RD32I::R31);
  return Reserved;
}

const TargetRegisterClass *
RD32IRegisterInfo::getPointerRegClass(unsigned) const {
  return &RD32I::GPRRegClass;
}

bool RD32IRegisterInfo::eliminateFrameIndex(MachineBasicBlock::iterator I,
                                            int SPAdj, unsigned FIOperandNum,
                                            RegScavenger *) const {
  MachineInstr &MI = *I;
  assert(SPAdj == 0 && "RD32I reserves the call frame in the prologue");

  if (FIOperandNum + 1 >= MI.getNumOperands() ||
      !MI.getOperand(FIOperandNum + 1).isImm())
    reportFatalUsageError("unsupported RD32I frame reference");

  const MachineFunction &MF = *MI.getMF();
  const TargetFrameLowering &TFI = *MF.getSubtarget().getFrameLowering();
  MachineOperand &FrameIndex = MI.getOperand(FIOperandNum);
  MachineOperand &Immediate = MI.getOperand(FIOperandNum + 1);

  Register FrameReg;
  int64_t FrameOffset =
      TFI.getFrameIndexReference(MF, FrameIndex.getIndex(), FrameReg)
          .getFixed();
  if (!isInt<12>(Immediate.getImm()) ||
      !isInt<12>(FrameOffset + Immediate.getImm()))
    reportFatalUsageError(
        "RD32I frame offset does not fit a signed 12-bit immediate");

  FrameIndex.ChangeToRegister(FrameReg, /*isDef=*/false);
  Immediate.setImm(FrameOffset + Immediate.getImm());
  return false;
}

Register RD32IRegisterInfo::getFrameRegister(const MachineFunction &) const {
  return RD32I::R2;
}
