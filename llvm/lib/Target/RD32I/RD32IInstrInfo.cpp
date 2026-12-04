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

bool RD32IInstrInfo::analyzeBranch(MachineBasicBlock &MBB,
                                   MachineBasicBlock *&TBB,
                                   MachineBasicBlock *&FBB,
                                   SmallVectorImpl<MachineOperand> &Cond,
                                   bool /*AllowModify*/) const {
  TBB = FBB = nullptr;
  Cond.clear();
  auto Branch = MBB.getFirstTerminator();
  if (Branch == MBB.end())
    return false;

  auto Next = next_nodbg(Branch, MBB.end());
  if (Branch->getOpcode() == RD32I::PseudoBR && Next == MBB.end()) {
    TBB = Branch->getOperand(0).getMBB();
    return false;
  }

  if (!Branch->getDesc().isConditionalBranch())
    return true;

  if (Next != MBB.end()) {
    if (Next->getOpcode() != RD32I::PseudoBR ||
        next_nodbg(Next, MBB.end()) != MBB.end())
      return true;
    FBB = Next->getOperand(0).getMBB();
  }

  TBB = Branch->getOperand(2).getMBB();
  Cond.push_back(MachineOperand::CreateImm(Branch->getOpcode()));
  Cond.push_back(Branch->getOperand(0));
  Cond.push_back(Branch->getOperand(1));
  return false;
}

unsigned RD32IInstrInfo::insertBranch(
    MachineBasicBlock &MBB, MachineBasicBlock *TBB, MachineBasicBlock *FBB,
    ArrayRef<MachineOperand> Cond, const DebugLoc &DL, int *BytesAdded) const {
  assert(TBB && "Expected a branch target");
  assert((Cond.empty() ? !FBB : Cond.size() == 3) &&
         "Invalid branch condition");

  unsigned Count = 0;
  int Bytes = 0;
  if (!Cond.empty()) {
    const MCInstrDesc &Branch = get(Cond[0].getImm());
    BuildMI(&MBB, DL, Branch).add(Cond[1]).add(Cond[2]).addMBB(TBB);
    ++Count;
    Bytes += Branch.getSize();
  }

  MachineBasicBlock *UnconditionalTarget = Cond.empty() ? TBB : FBB;
  if (UnconditionalTarget) {
    const MCInstrDesc &Jump = get(RD32I::PseudoBR);
    BuildMI(&MBB, DL, Jump).addMBB(UnconditionalTarget);
    ++Count;
    Bytes += Jump.getSize();
  }

  if (BytesAdded)
    *BytesAdded = Bytes;
  return Count;
}

unsigned RD32IInstrInfo::removeBranch(MachineBasicBlock &MBB,
                                      int *BytesRemoved) const {
  unsigned Count = 0;
  int Bytes = 0;
  for (auto I = MBB.getLastNonDebugInstr(); I != MBB.end();
       I = MBB.getLastNonDebugInstr()) {
    if (I->getOpcode() != RD32I::PseudoBR &&
        !I->getDesc().isConditionalBranch())
      break;
    Bytes += I->getDesc().getSize();
    I->eraseFromParent();
    ++Count;
  }

  if (BytesRemoved)
    *BytesRemoved = Bytes;
  return Count;
}

bool RD32IInstrInfo::reverseBranchCondition(
    SmallVectorImpl<MachineOperand> &Cond) const {
  assert(Cond.size() == 3 && "Invalid branch condition");
  unsigned Opcode = Cond[0].getImm();
  switch (Opcode) {
  case RD32I::BEQ:
  case RD32I::BNE:
    Cond[0].setImm(Opcode == RD32I::BEQ ? RD32I::BNE : RD32I::BEQ);
    return false;
  case RD32I::BLT:
  case RD32I::BGE:
    Cond[0].setImm(Opcode == RD32I::BLT ? RD32I::BGE : RD32I::BLT);
    return false;
  case RD32I::BLTU:
  case RD32I::BGEU:
    Cond[0].setImm(Opcode == RD32I::BLTU ? RD32I::BGEU : RD32I::BLTU);
    return false;
  default:
    return true;
  }
}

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
