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
#include "llvm/CodeGen/MachineFrameInfo.h"
#include "llvm/CodeGen/MachineInstrBuilder.h"

#define GET_INSTRINFO_CTOR_DTOR
#include "RD32IGenInstrInfo.inc"

using namespace llvm;

RD32IInstrInfo::RD32IInstrInfo(const RD32ISubtarget &STI,
                               const RD32IRegisterInfo &RI)
    : RD32IGenInstrInfo(STI, RI, RD32I::ADJCALLSTACKDOWN, RD32I::ADJCALLSTACKUP,
                        /*CatchRetOpcode=*/~0u, RD32I::PseudoRET) {}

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

void RD32IInstrInfo::storeRegToStackSlot(
    MachineBasicBlock &MBB, MachineBasicBlock::iterator I, Register SrcReg,
    bool IsKill, int FrameIndex, const TargetRegisterClass *RC, Register VReg,
    MachineInstr::MIFlag Flags) const {
  assert(RD32I::GPRRegClass.hasSubClassEq(RC));
  MachineFunction &MF = *MBB.getParent();
  const MachineFrameInfo &MFI = MF.getFrameInfo();
  MachineMemOperand *MMO = MF.getMachineMemOperand(
      MachinePointerInfo::getFixedStack(MF, FrameIndex),
      MachineMemOperand::MOStore, MFI.getObjectSize(FrameIndex),
      MFI.getObjectAlign(FrameIndex));
  BuildMI(MBB, I, DebugLoc(), get(RD32I::SW))
      .addReg(SrcReg, getKillRegState(IsKill))
      .addFrameIndex(FrameIndex)
      .addImm(0)
      .addMemOperand(MMO)
      .setMIFlag(Flags);
}

void RD32IInstrInfo::loadRegFromStackSlot(MachineBasicBlock &MBB,
                                          MachineBasicBlock::iterator I,
                                          Register DestReg, int FrameIndex,
                                          const TargetRegisterClass *RC,
                                          Register VReg, unsigned SubReg,
                                          MachineInstr::MIFlag Flags) const {
  assert(RD32I::GPRRegClass.hasSubClassEq(RC) && SubReg == 0);
  MachineFunction &MF = *MBB.getParent();
  const MachineFrameInfo &MFI = MF.getFrameInfo();
  MachineMemOperand *MMO = MF.getMachineMemOperand(
      MachinePointerInfo::getFixedStack(MF, FrameIndex),
      MachineMemOperand::MOLoad, MFI.getObjectSize(FrameIndex),
      MFI.getObjectAlign(FrameIndex));
  BuildMI(MBB, I, DebugLoc(), get(RD32I::LW), DestReg)
      .addFrameIndex(FrameIndex)
      .addImm(0)
      .addMemOperand(MMO)
      .setMIFlag(Flags);
}
