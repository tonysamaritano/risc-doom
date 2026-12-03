//===-- RD32IMCTargetDesc.cpp - RD32I Target Descriptions
//------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "RD32IMCTargetDesc.h"
#include "RD32IInstPrinter.h"
#include "TargetInfo/RD32ITargetInfo.h"
#include "llvm/MC/MCAsmInfoELF.h"
#include "llvm/MC/MCDwarf.h"
#include "llvm/MC/MCInst.h"
#include "llvm/MC/MCInstrAnalysis.h"
#include "llvm/MC/MCInstrInfo.h"
#include "llvm/MC/MCRegisterInfo.h"
#include "llvm/MC/MCSubtargetInfo.h"
#include "llvm/MC/TargetRegistry.h"

#define GET_INSTRINFO_MC_DESC
#include "RD32IGenInstrInfo.inc"

#define GET_REGINFO_MC_DESC
#include "RD32IGenRegisterInfo.inc"

#define GET_SUBTARGETINFO_MC_DESC
#include "RD32IGenSubtargetInfo.inc"

using namespace llvm;

namespace {
class RD32IMCAsmInfo : public MCAsmInfoELF {
public:
  RD32IMCAsmInfo(const MCRegisterInfo &MRI, const MCTargetOptions &Options)
      : MCAsmInfoELF(Options) {
    MinInstAlignment = 4;
    UsesCFIWithoutEH = true;
    DwarfRegNumForCFI = true;
    unsigned SP = MRI.getDwarfRegNum(RD32I::R2, /*IsEH=*/true);
    addInitialFrameState(MCCFIInstruction::cfiDefCfa(nullptr, SP, 0));
  }
};

class RD32IMCInstrAnalysis : public MCInstrAnalysis {
public:
  explicit RD32IMCInstrAnalysis(const MCInstrInfo *Info)
      : MCInstrAnalysis(Info) {}

  bool evaluateBranch(const MCInst &Inst, uint64_t Addr, uint64_t Size,
                      uint64_t &Target) const override {
    const auto Operands = Info->get(Inst.getOpcode()).operands();
    if (Operands.empty() || Operands.back().OperandType != MCOI::OPERAND_PCREL)
      return false;
    const MCOperand &Offset = Inst.getOperand(Operands.size() - 1);
    if (!Offset.isImm())
      return false;
    Target = static_cast<uint32_t>(Addr + Offset.getImm());
    return true;
  }
};
} // namespace

static MCAsmInfo *createRD32IMCAsmInfo(const MCRegisterInfo &MRI,
                                       const Triple &,
                                       const MCTargetOptions &Options) {
  return new RD32IMCAsmInfo(MRI, Options);
}

static MCInstrInfo *createRD32IMCInstrInfo() {
  auto *Info = new MCInstrInfo();
  InitRD32IMCInstrInfo(Info);
  return Info;
}

static MCRegisterInfo *createRD32IMCRegisterInfo(const Triple &) {
  auto *Info = new MCRegisterInfo();
  InitRD32IMCRegisterInfo(Info, RD32I::R1);
  return Info;
}

static MCSubtargetInfo *
createRD32IMCSubtargetInfo(const Triple &TT, StringRef CPU, StringRef FS) {
  if (CPU.empty())
    CPU = "generic";
  return createRD32IMCSubtargetInfoImpl(TT, CPU, CPU, FS);
}

static MCInstPrinter *createRD32IMCInstPrinter(const Triple &, unsigned Variant,
                                               const MCAsmInfo &MAI,
                                               const MCInstrInfo &MII,
                                               const MCRegisterInfo &MRI) {
  if (Variant == 0)
    return new RD32IInstPrinter(MAI, MII, MRI);
  return nullptr;
}

extern "C" LLVM_ABI LLVM_EXTERNAL_VISIBILITY void
LLVMInitializeRD32ITargetMC() {
  Target &T = getTheRD32ITarget();
  RegisterMCAsmInfoFn X(T, createRD32IMCAsmInfo);
  TargetRegistry::RegisterMCInstrInfo(T, createRD32IMCInstrInfo);
  TargetRegistry::RegisterMCRegInfo(T, createRD32IMCRegisterInfo);
  TargetRegistry::RegisterMCSubtargetInfo(T, createRD32IMCSubtargetInfo);
  TargetRegistry::RegisterMCCodeEmitter(T, createRD32IMCCodeEmitter);
  TargetRegistry::RegisterMCAsmBackend(T, createRD32IAsmBackend);
  TargetRegistry::RegisterMCInstPrinter(T, createRD32IMCInstPrinter);
  RegisterMCInstrAnalysis<RD32IMCInstrAnalysis> Y(T);
}
