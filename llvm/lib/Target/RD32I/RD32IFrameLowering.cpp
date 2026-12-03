//===-- RD32IFrameLowering.cpp - RD32I stack frames ---------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "RD32IFrameLowering.h"
#include "MCTargetDesc/RD32IMCTargetDesc.h"
#include "llvm/CodeGen/CFIInstBuilder.h"
#include "llvm/CodeGen/MachineFrameInfo.h"
#include "llvm/CodeGen/MachineFunction.h"
#include "llvm/CodeGen/MachineInstrBuilder.h"
#include "llvm/CodeGen/TargetInstrInfo.h"
#include "llvm/IR/Instructions.h"
#include "llvm/Support/ErrorHandling.h"
#include "llvm/Support/MathExtras.h"
#include "llvm/Target/TargetMachine.h"

using namespace llvm;

void RD32IFrameLowering::processFunctionBeforeFrameFinalized(
    MachineFunction &MF, RegScavenger *) const {
  const MachineFrameInfo &MFI = MF.getFrameInfo();
  const Function &F = MF.getFunction();
  if (MFI.hasVarSizedObjects())
    reportFatalUsageError("RD32I does not support dynamic stack allocation");
  if (MF.getTarget().Options.DisableFramePointerElim(MF))
    reportFatalUsageError("RD32I does not support a dedicated frame pointer");
  if (MFI.getMaxAlign() > getStackAlign() || F.hasFnAttribute("stackrealign"))
    reportFatalUsageError("RD32I does not support stack realignment");
  if (F.hasFnAttribute(Attribute::Naked) && MFI.hasStackObjects())
    reportFatalUsageError("RD32I naked functions cannot use stack objects");

  // MachineFrameInfo may clamp object alignment when realignment is disabled.
  for (int I = MFI.getObjectIndexBegin(); I != MFI.getObjectIndexEnd(); ++I) {
    const AllocaInst *AI = MFI.getObjectAllocation(I);
    if (AI && !MFI.isDeadObjectIndex(I) && AI->getAlign() > getStackAlign())
      reportFatalUsageError(
          "RD32I does not support over-aligned stack objects");
  }
}

void RD32IFrameLowering::emitPrologue(MachineFunction &MF,
                                      MachineBasicBlock &MBB) const {
  uint64_t StackSize = MF.getFrameInfo().getStackSize();
  if (StackSize == 0)
    return;
  if (!isUInt<11>(StackSize))
    reportFatalUsageError("RD32I stack frame exceeds 2032 bytes");

  const TargetInstrInfo &TII = *MF.getSubtarget().getInstrInfo();
  auto I = MBB.begin();
  BuildMI(MBB, I, DebugLoc(), TII.get(RD32I::ADDI), RD32I::R2)
      .addReg(RD32I::R2)
      .addImm(-static_cast<int64_t>(StackSize))
      .setMIFlag(MachineInstr::FrameSetup);

  if (!MF.needsFrameMoves())
    return;
  CFIInstBuilder CFI(MBB, I, MachineInstr::FrameSetup);
  CFI.buildDefCFAOffset(StackSize);

  // PEI places the single-instruction saves at the beginning of the block.
  const MachineFrameInfo &MFI = MF.getFrameInfo();
  for (const CalleeSavedInfo &CS : MFI.getCalleeSavedInfo()) {
    assert(I->getOpcode() == RD32I::SW &&
           I->getOperand(1).getIndex() == CS.getFrameIdx());
    CFI.setInsertPoint(++I);
    CFI.buildOffset(CS.getReg(), MFI.getObjectOffset(CS.getFrameIdx()));
  }
}

void RD32IFrameLowering::emitEpilogue(MachineFunction &MF,
                                      MachineBasicBlock &MBB) const {
  uint64_t StackSize = MF.getFrameInfo().getStackSize();
  if (StackSize == 0)
    return;

  const TargetInstrInfo &TII = *MF.getSubtarget().getInstrInfo();
  auto I = MBB.getFirstTerminator();
  bool EmitCFI = MF.needsFrameMoves();
  CFIInstBuilder CFI(MBB, I, MachineInstr::FrameDestroy);
  if (EmitCFI)
    for (const CalleeSavedInfo &CS : MF.getFrameInfo().getCalleeSavedInfo())
      CFI.buildRestore(CS.getReg());

  BuildMI(MBB, I, DebugLoc(), TII.get(RD32I::ADDI), RD32I::R2)
      .addReg(RD32I::R2)
      .addImm(StackSize)
      .setMIFlag(MachineInstr::FrameDestroy);
  if (EmitCFI)
    CFI.buildDefCFAOffset(0);
}

MachineBasicBlock::iterator RD32IFrameLowering::eliminateCallFramePseudoInstr(
    MachineFunction &, MachineBasicBlock &MBB,
    MachineBasicBlock::iterator I) const {
  return MBB.erase(I);
}

bool RD32IFrameLowering::hasFPImpl(const MachineFunction &) const {
  return false;
}

int RD32IFrameLowering::getInitialCFAOffset(const MachineFunction &) const {
  return 0;
}

Register
RD32IFrameLowering::getInitialCFARegister(const MachineFunction &) const {
  return RD32I::R2;
}

void RD32IFrameLowering::resetCFIToInitialState(MachineBasicBlock &MBB) const {
  CFIInstBuilder CFI(MBB, MBB.begin(), MachineInstr::NoFlags);
  CFI.buildDefCFA(RD32I::R2, 0);
  for (const CalleeSavedInfo &CS :
       MBB.getParent()->getFrameInfo().getCalleeSavedInfo())
    CFI.buildRestore(CS.getReg());
}
