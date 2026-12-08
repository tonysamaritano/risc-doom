//===-- RD32ISubtarget.h - RD32I subtarget --------------------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIB_TARGET_RD32I_RD32ISUBTARGET_H
#define LLVM_LIB_TARGET_RD32I_RD32ISUBTARGET_H

#include "RD32IFrameLowering.h"
#include "RD32IISelLowering.h"
#include "RD32IInstrInfo.h"
#include "RD32IRegisterInfo.h"
#include "llvm/CodeGen/SelectionDAGTargetInfo.h"
#include "llvm/CodeGen/TargetSubtargetInfo.h"

#define GET_SUBTARGETINFO_HEADER
#include "RD32IGenSubtargetInfo.inc"

namespace llvm {
class RD32ITargetMachine;

class RD32ISubtarget : public RD32IGenSubtargetInfo {
#define GET_SUBTARGETINFO_MACRO(ATTRIBUTE, DEFAULT, GETTER)                    \
  bool ATTRIBUTE = DEFAULT;
#include "RD32IGenSubtargetInfo.inc"

  RD32ISubtarget &initializeFeatures(StringRef FS);

  RD32IRegisterInfo RegInfo;
  RD32IInstrInfo InstrInfo;
  RD32IFrameLowering FrameLowering;
  RD32ITargetLowering TLInfo;
  SelectionDAGTargetInfo TSInfo;

public:
  RD32ISubtarget(const Triple &TT, StringRef CPU, StringRef FS,
                 const RD32ITargetMachine &TM);

  void ParseSubtargetFeatures(StringRef CPU, StringRef TuneCPU, StringRef FS);
#define GET_SUBTARGETINFO_MACRO(ATTRIBUTE, DEFAULT, GETTER)                    \
  bool GETTER() const { return ATTRIBUTE; }
#include "RD32IGenSubtargetInfo.inc"

  bool useAA() const override { return true; }
  bool enableMachineScheduler() const override { return true; }

  const RD32IRegisterInfo *getRegisterInfo() const override { return &RegInfo; }
  const RD32IInstrInfo *getInstrInfo() const override { return &InstrInfo; }
  const RD32IFrameLowering *getFrameLowering() const override {
    return &FrameLowering;
  }
  const RD32ITargetLowering *getTargetLowering() const override {
    return &TLInfo;
  }
  const SelectionDAGTargetInfo *getSelectionDAGInfo() const override {
    return &TSInfo;
  }
};
} // namespace llvm

#endif
