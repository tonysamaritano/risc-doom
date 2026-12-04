//===-- RD32IMCTargetDesc.h - RD32I Target Descriptions ----------*- C++
//-*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIB_TARGET_RD32I_MCTARGETDESC_RD32IMCTARGETDESC_H
#define LLVM_LIB_TARGET_RD32I_MCTARGETDESC_RD32IMCTARGETDESC_H

#include <cstdint>
#include <memory>

namespace llvm {
class MCAsmBackend;
class MCCodeEmitter;
class MCContext;
class MCInstrInfo;
class MCObjectTargetWriter;
class MCRegisterInfo;
class MCSubtargetInfo;
class MCTargetOptions;
class Target;

MCCodeEmitter *createRD32IMCCodeEmitter(const MCInstrInfo &MCII,
                                        MCContext &Ctx);
MCAsmBackend *createRD32IAsmBackend(const Target &T, const MCSubtargetInfo &STI,
                                    const MCRegisterInfo &MRI,
                                    const MCTargetOptions &Options);
std::unique_ptr<MCObjectTargetWriter> createRD32IELFObjectWriter(uint8_t OSABI);
} // namespace llvm

#define GET_REGINFO_ENUM
#include "RD32IGenRegisterInfo.inc"

#define GET_INSTRINFO_ENUM
#include "RD32IGenInstrInfo.inc"

#define GET_SUBTARGETINFO_ENUM
#include "RD32IGenSubtargetInfo.inc"

#endif // LLVM_LIB_TARGET_RD32I_MCTARGETDESC_RD32IMCTARGETDESC_H
