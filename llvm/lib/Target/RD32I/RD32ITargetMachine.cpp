//===-- RD32ITargetMachine.cpp - RD32I target machine -------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "RD32ITargetMachine.h"
#include "RD32I.h"
#include "RD32IMachineFunctionInfo.h"
#include "TargetInfo/RD32ITargetInfo.h"
#include "llvm/ADT/Twine.h"
#include "llvm/CodeGen/TargetLoweringObjectFileImpl.h"
#include "llvm/CodeGen/TargetPassConfig.h"
#include "llvm/IR/Function.h"
#include "llvm/MC/TargetRegistry.h"
#include "llvm/PassRegistry.h"
#include "llvm/Support/Compiler.h"

using namespace llvm;

extern "C" LLVM_ABI LLVM_EXTERNAL_VISIBILITY void LLVMInitializeRD32ITarget() {
  RegisterTargetMachine<RD32ITargetMachine> X(getTheRD32ITarget());
  PassRegistry &PR = *PassRegistry::getPassRegistry();
  initializeRD32IAsmPrinterPass(PR);
  initializeRD32IDAGToDAGISelLegacyPass(PR);
}

RD32ITargetMachine::RD32ITargetMachine(const Target &T, const Triple &TT,
                                       StringRef CPU, StringRef FS,
                                       const TargetOptions &Options,
                                       std::optional<Reloc::Model> RM,
                                       std::optional<CodeModel::Model> CM,
                                       CodeGenOptLevel OL, bool JIT)
    : CodeGenTargetMachineImpl(T, TT.computeDataLayout(), TT, CPU, FS, Options,
                               RM.value_or(Reloc::Static),
                               getEffectiveCodeModel(CM, CodeModel::Small), OL),
      TLOF(std::make_unique<TargetLoweringObjectFileELF>()) {
  initAsmInfo();
}

RD32ITargetMachine::~RD32ITargetMachine() = default;

const RD32ISubtarget *
RD32ITargetMachine::getSubtargetImpl(const Function &F) const {
  Attribute CPUAttr = F.getFnAttribute("target-cpu");
  Attribute FSAttr = F.getFnAttribute("target-features");
  StringRef CPU = CPUAttr.isValid() ? CPUAttr.getValueAsString() : TargetCPU;
  StringRef FS = FSAttr.isValid() ? FSAttr.getValueAsString() : TargetFS;

  auto &Subtarget = SubtargetMap[(Twine(CPU) + "," + FS).str()];
  if (!Subtarget)
    Subtarget = std::make_unique<RD32ISubtarget>(TargetTriple, CPU, FS, *this);
  return Subtarget.get();
}

MachineFunctionInfo *RD32ITargetMachine::createMachineFunctionInfo(
    BumpPtrAllocator &Allocator, const Function &F,
    const TargetSubtargetInfo *STI) const {
  return MachineFunctionInfo::create<RD32IMachineFunctionInfo>(Allocator, F,
                                                               STI);
}

namespace {
class RD32IPassConfig : public TargetPassConfig {
public:
  RD32IPassConfig(RD32ITargetMachine &TM, PassManagerBase &PM)
      : TargetPassConfig(TM, PM) {}

  bool addInstSelector() override {
    addPass(createRD32IISelDag(getTM<RD32ITargetMachine>(), getOptLevel()));
    return false;
  }
};
} // namespace

TargetPassConfig *RD32ITargetMachine::createPassConfig(PassManagerBase &PM) {
  return new RD32IPassConfig(*this, PM);
}
