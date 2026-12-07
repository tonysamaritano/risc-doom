//===-- RD32I.td - RISC-DOOM target ------------------------*- tablegen -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

include "llvm/Target/Target.td"

def FeatureM : SubtargetFeature<"m", "HasM", "true",
                                "Enable the RD32IM integer M extension">;
def HasM : Predicate<"Subtarget->hasM()">,
           AssemblerPredicate<(all_of FeatureM), "the RD32IM extension (+m)">;

def FeatureDFix : SubtargetFeature<"dfix", "HasDFix", "true",
                                   "Enable RISC-DOOM fixed-point arithmetic">;
def HasDFix : Predicate<"Subtarget->hasDFix()">,
              AssemblerPredicate<(all_of FeatureDFix), "the dfix extension (+dfix)">;

def FeatureDSpot : SubtargetFeature<"dspot", "HasDSpot", "true",
                                    "Enable RISC-DOOM spot indexing">;
def HasDSpot : Predicate<"Subtarget->hasDSpot()">,
               AssemblerPredicate<(all_of FeatureDSpot), "the dspot extension (+dspot)">;

def FeatureDLbux : SubtargetFeature<"dlbux", "HasDLbux", "true",
                                    "Enable RISC-DOOM indexed byte loads">;
def HasDLbux : Predicate<"Subtarget->hasDLbux()">,
               AssemblerPredicate<(all_of FeatureDLbux), "the dlbux extension (+dlbux)">;

include "RD32IRegisterInfo.td"
include "RD32ICallingConv.td"
include "RD32IInstrInfo.td"

defm : RemapAllTargetPseudoPointerOperands<GPR>;

def RD32IInstrInfo : InstrInfo;
def : ProcessorModel<"generic", NoSchedModel, []>;

def RD32IAsmParser : AsmParser {
  let ShouldEmitMatchRegisterAltName = true;
}

def RD32I : Target {
  let InstructionSet = RD32IInstrInfo;
  let AssemblyParsers = [RD32IAsmParser];
}
