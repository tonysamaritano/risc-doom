//===-- RD32IInstrInfo.cpp - RD32I instructions -------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "RD32IInstrInfo.h"
#include "MCTargetDesc/RD32IMCTargetDesc.h"
#include "RD32ISubtarget.h"
#include "llvm/CodeGen/MachineInstrBuilder.h"
#include "llvm/Support/ErrorHandling.h"

#define GET_INSTRINFO_CTOR_DTOR
#include "RD32IGenInstrInfo.inc"

using namespace llvm;

RD32IInstrInfo::RD32IInstrInfo(const RD32ISubtarget &STI,
                               const RD32IRegisterInfo &RI)
    : RD32IGenInstrInfo(STI, RI, /*CFSetupOpcode=*/~0u,
                        /*CFDestroyOpcode=*/~0u, /*CatchRetOpcode=*/~0u,
                        RD32I::PseudoRET) {}

void RD32IInstrInfo::copyPhysReg(MachineBasicBlock &MBB,
                                 MachineBasicBlock::iterator MI,
                                 const DebugLoc &DL, Register DestReg,
                                 Register SrcReg, bool KillSrc,
                                 bool RenamableDest, bool RenamableSrc) const {
  assert(RD32I::GPRRegClass.contains(DestReg, SrcReg));
  BuildMI(MBB, MI, DL, get(RD32I::ADDI))
      .addDef(DestReg, getRenamableRegState(RenamableDest))
      .addUse(SrcReg,
              getKillRegState(KillSrc) | getRenamableRegState(RenamableSrc))
      .addImm(0);
}

void RD32IInstrInfo::storeRegToStackSlot(MachineBasicBlock &,
                                         MachineBasicBlock::iterator, Register,
                                         bool, int, const TargetRegisterClass *,
                                         Register, MachineInstr::MIFlag) const {
  reportFatalUsageError("RD32I does not support register spills");
}

void RD32IInstrInfo::loadRegFromStackSlot(MachineBasicBlock &,
                                          MachineBasicBlock::iterator, Register,
                                          int, const TargetRegisterClass *,
                                          Register, unsigned,
                                          MachineInstr::MIFlag) const {
  reportFatalUsageError("RD32I does not support reloading spilled registers");
}
