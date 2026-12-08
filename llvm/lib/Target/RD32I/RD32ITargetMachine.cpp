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
#include "llvm/Analysis/LoopInfo.h"
#include "llvm/Analysis/ScalarEvolutionExpressions.h"
#include "llvm/CodeGen/BasicTTIImpl.h"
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

namespace {
class RD32ITTI final : public BasicTTIImpl {
public:
  using BasicTTIImpl::BasicTTIImpl;

  void getUnrollingPreferences(Loop *L, ScalarEvolution &SE,
                               TargetTransformInfo::UnrollingPreferences &UP,
                               OptimizationRemarkEmitter *ORE) const override {
    BasicTTIImpl::getUnrollingPreferences(L, SE, UP, ORE);
    const Function *F = L->getHeader()->getParent();
    if (F->hasOptSize() || F->hasFnAttribute(Attribute::Cold) ||
        L->getNumBlocks() != 1)
      return;

    // Only spend code size on an indexed load whose address uses another
    // load from this iteration. Independent iterations can hide that use.
    bool HasDependentLoad = false;
    bool WritesAdjacentBytes = false;
    for (Instruction &I : *L->getHeader()) {
      if (auto *Store = dyn_cast<StoreInst>(&I)) {
        if (!Store->isSimple())
          return;
        if (Store->getValueOperand()->getType()->isIntegerTy(8)) {
          const auto *Addr =
              dyn_cast<SCEVAddRecExpr>(SE.getSCEV(Store->getPointerOperand()));
          WritesAdjacentBytes |= Addr && Addr->getLoop() == L &&
                                 Addr->getStepRecurrence(SE)->isOne();
        }
      }
      if (auto *Call = dyn_cast<CallBase>(&I)) {
        const Function *Callee = Call->getCalledFunction();
        if (!Callee || !Callee->isIntrinsic() || !Callee->doesNotAccessMemory())
          return;
      }
      if (const auto *Load = dyn_cast<LoadInst>(&I)) {
        if (!Load->isSimple())
          return;
        if (const auto *GEP =
                dyn_cast<GetElementPtrInst>(Load->getPointerOperand()))
          for (const auto &Index : GEP->indices()) {
            const Value *V = Index.get();
            if (const auto *Cast = dyn_cast<CastInst>(V))
              V = Cast->getOperand(0);
            if (const auto *Source = dyn_cast<LoadInst>(V))
              HasDependentLoad |= Source->getParent() == L->getHeader();
          }
      }
    }
    if (!HasDependentLoad)
      return;
    UP.Partial = true;
    UP.Runtime = true;
    // Larger groups paid off for consecutive byte stores; strided stores
    // favored smaller groups. Let LLVM reduce the factor for expensive bodies.
    UP.DefaultUnrollRuntimeCount = WritesAdjacentBytes ? 8 : 4;
    UP.PartialThreshold = 96;
  }
};
} // namespace

TargetTransformInfo
RD32ITargetMachine::getTargetTransformInfo(const Function &F) const {
  return TargetTransformInfo(std::make_unique<RD32ITTI>(this, F));
}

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
