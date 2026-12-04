//===-- RD32ISubtarget.cpp - RD32I subtarget ----------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "RD32ISubtarget.h"
#include "MCTargetDesc/RD32IMCTargetDesc.h"
#include "llvm/MC/TargetRegistry.h"

using namespace llvm;

#define DEBUG_TYPE "rd32i-subtarget"

#define GET_SUBTARGETINFO_TARGET_DESC
#define GET_SUBTARGETINFO_CTOR
#include "RD32IGenSubtargetInfo.inc"

RD32ISubtarget &RD32ISubtarget::initializeFeatures(StringRef FS) {
  ParseSubtargetFeatures(getCPU(), getTuneCPU(), FS);
  return *this;
}

RD32ISubtarget::RD32ISubtarget(const Triple &TT, StringRef CPU, StringRef FS,
                               const RD32ITargetMachine &TM)
    : RD32IGenSubtargetInfo(TT, CPU.empty() ? "generic" : CPU,
                            CPU.empty() ? "generic" : CPU, FS),
      InstrInfo(initializeFeatures(FS), RegInfo), TLInfo(TM, *this) {}
