//===-- RD32IELFObjectWriter.cpp - RD32I ELF Writer -----------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "RD32IFixupKinds.h"
#include "RD32IMCTargetDesc.h"
#include "llvm/MC/MCELFObjectWriter.h"
#include "llvm/Support/ErrorHandling.h"

using namespace llvm;

namespace {
class RD32IELFObjectWriter : public MCELFObjectTargetWriter {
public:
  explicit RD32IELFObjectWriter(uint8_t OSABI)
      : MCELFObjectTargetWriter(/*Is64Bit=*/false, OSABI, ELF::EM_RD32I,
                                /*HasRelocationAddend=*/true) {}

  unsigned getRelocType(const MCFixup &Fixup, const MCValue &,
                        bool IsPCRel) const override {
    switch (Fixup.getKind()) {
    case FK_Data_4:
      return IsPCRel ? ELF::R_RD32I_32_PCREL : ELF::R_RD32I_32;
    case RD32I::fixup_rd32i_branch:
      return ELF::R_RD32I_BRANCH;
    case RD32I::fixup_rd32i_jal:
      return ELF::R_RD32I_JAL;
    case RD32I::fixup_rd32i_hi20:
      return ELF::R_RD32I_HI20;
    case RD32I::fixup_rd32i_lo12:
      return ELF::R_RD32I_LO12;
    default:
      llvm_unreachable("Unsupported RD32I relocation");
    }
  }
};
} // namespace

std::unique_ptr<MCObjectTargetWriter>
llvm::createRD32IELFObjectWriter(uint8_t OSABI) {
  return std::make_unique<RD32IELFObjectWriter>(OSABI);
}
