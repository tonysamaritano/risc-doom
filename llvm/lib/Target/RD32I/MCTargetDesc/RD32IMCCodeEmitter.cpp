//===-- RD32IMCCodeEmitter.cpp - Encode RD32I Instructions
//-----------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "RD32IFixupKinds.h"
#include "RD32IMCTargetDesc.h"
#include "llvm/MC/MCCodeEmitter.h"
#include "llvm/MC/MCContext.h"
#include "llvm/MC/MCInst.h"
#include "llvm/MC/MCInstBuilder.h"
#include "llvm/MC/MCRegisterInfo.h"
#include "llvm/Support/EndianStream.h"

using namespace llvm;

namespace {
class RD32IMCCodeEmitter : public MCCodeEmitter {
  MCContext &Ctx;

  uint32_t getPCRelativeOpValue(const MCInst &Inst, unsigned OpNo,
                                SmallVectorImpl<MCFixup> &Fixups,
                                RD32I::Fixups Kind) const {
    const MCOperand &Operand = Inst.getOperand(OpNo);
    if (Operand.isImm())
      return RD32I::encodePCRelativeOffset(Ctx, Inst.getLoc(), Operand.getImm(),
                                           Kind);
    Fixups.push_back(
        MCFixup::create(0, Operand.getExpr(), Kind, /*PCRel=*/true));
    return 0;
  }

  uint64_t getBinaryCodeForInstr(const MCInst &Inst,
                                 SmallVectorImpl<MCFixup> &Fixups,
                                 const MCSubtargetInfo &STI) const;

  void encodeLoadAddress(const MCInst &Inst, SmallVectorImpl<char> &CB,
                         SmallVectorImpl<MCFixup> &Fixups,
                         const MCSubtargetInfo &STI) const {
    MCRegister Dest = Inst.getOperand(0).getReg();
    const MCOperand &Address = Inst.getOperand(1);
    uint32_t Value = 0;
    if (Address.isImm()) {
      Value = Address.getImm();
    } else {
      Fixups.push_back(MCFixup::create(0, Address.getExpr(),
                                      RD32I::fixup_rd32i_hi20));
      Fixups.push_back(MCFixup::create(4, Address.getExpr(),
                                      RD32I::fixup_rd32i_lo12));
    }

    encodeInstruction(
        MCInstBuilder(RD32I::LUI).addReg(Dest).addImm((Value + 0x800u) >> 12),
        CB, Fixups, STI);
    encodeInstruction(MCInstBuilder(RD32I::ADDI)
                          .addReg(Dest)
                          .addReg(Dest)
                          .addImm(Value & 0xfff),
                      CB, Fixups, STI);
  }

  uint32_t getMachineOpValue(const MCInst &Inst, const MCOperand &Operand,
                             SmallVectorImpl<MCFixup> &,
                             const MCSubtargetInfo &) const {
    if (Operand.isReg())
      return Ctx.getRegisterInfo()->getEncodingValue(Operand.getReg());
    if (Operand.isImm())
      return static_cast<uint32_t>(Operand.getImm());
    Ctx.reportError(Inst.getLoc(), "expected a register or integer immediate");
    return 0;
  }

  uint32_t getBranchTargetOpValue(const MCInst &Inst, unsigned OpNo,
                                  SmallVectorImpl<MCFixup> &Fixups,
                                  const MCSubtargetInfo &) const {
    return getPCRelativeOpValue(Inst, OpNo, Fixups, RD32I::fixup_rd32i_branch);
  }

  uint32_t getJumpTargetOpValue(const MCInst &Inst, unsigned OpNo,
                                SmallVectorImpl<MCFixup> &Fixups,
                                const MCSubtargetInfo &) const {
    return getPCRelativeOpValue(Inst, OpNo, Fixups, RD32I::fixup_rd32i_jal);
  }

public:
  explicit RD32IMCCodeEmitter(MCContext &Ctx) : Ctx(Ctx) {}

  void encodeInstruction(const MCInst &Inst, SmallVectorImpl<char> &CB,
                         SmallVectorImpl<MCFixup> &Fixups,
                         const MCSubtargetInfo &STI) const override {
    if (Inst.getOpcode() == RD32I::LA) {
      encodeLoadAddress(Inst, CB, Fixups, STI);
      return;
    }
    support::endian::write(
        CB, static_cast<uint32_t>(getBinaryCodeForInstr(Inst, Fixups, STI)),
        llvm::endianness::little);
  }
};
} // namespace

MCCodeEmitter *llvm::createRD32IMCCodeEmitter(const MCInstrInfo &,
                                              MCContext &Ctx) {
  return new RD32IMCCodeEmitter(Ctx);
}

#include "RD32IGenMCCodeEmitter.inc"
