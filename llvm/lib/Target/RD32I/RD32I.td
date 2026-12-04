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
