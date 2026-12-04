//===-- RD32IAsmBackend.cpp - RD32I Assembler Backend ---------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "RD32IFixupKinds.h"
#include "RD32IMCTargetDesc.h"
#include "llvm/MC/MCAsmBackend.h"
#include "llvm/MC/MCContext.h"
#include "llvm/MC/MCELFObjectWriter.h"
#include "llvm/MC/MCSubtargetInfo.h"
#include "llvm/MC/MCValue.h"
#include "llvm/Support/EndianStream.h"
#include "llvm/Support/MathExtras.h"

using namespace llvm;

uint32_t RD32I::encodePCRelativeOffset(MCContext &Ctx, SMLoc Loc,
                                       int64_t Offset, Fixups Kind) {
  const unsigned Width = Kind == fixup_rd32i_branch ? 12 : 20;
  if (Offset % 2 != 0) {
    Ctx.reportError(Loc, "PC-relative displacement must be 2-byte aligned");
    return 0;
  }
  if (!isIntN(Width + 1, Offset)) {
    Ctx.reportError(Loc, "PC-relative displacement out of range");
    return 0;
  }

  return static_cast<uint32_t>(Offset / 2) & maskTrailingOnes<uint32_t>(Width);
}

namespace {
class RD32IAsmBackend : public MCAsmBackend {
  uint8_t OSABI;

public:
  explicit RD32IAsmBackend(uint8_t OSABI)
      : MCAsmBackend(llvm::endianness::little), OSABI(OSABI) {}

  std::unique_ptr<MCObjectTargetWriter>
  createObjectTargetWriter() const override {
    return createRD32IELFObjectWriter(OSABI);
  }

  MCFixupKindInfo getFixupKindInfo(MCFixupKind Kind) const override {
    switch (Kind) {
    case RD32I::fixup_rd32i_branch:
      // The show-encoding interface can describe only one span. The other
      // five displacement bits occupy bits 11:7.
      return {"fixup_rd32i_branch", 25, 7, 0};
    case RD32I::fixup_rd32i_jal:
      return {"fixup_rd32i_jal", 12, 20, 0};
    case RD32I::fixup_rd32i_hi20:
      return {"fixup_rd32i_hi20", 12, 20, 0};
    case RD32I::fixup_rd32i_lo12:
      return {"fixup_rd32i_lo12", 20, 12, 0};
    default:
      return MCAsmBackend::getFixupKindInfo(Kind);
    }
  }

  std::optional<bool> evaluateFixup(const MCFragment &, MCFixup &Fixup,
                                    MCValue &Target, uint64_t &Value) override {
    const MCFixupKind Kind = Fixup.getKind();
    if ((Kind == RD32I::fixup_rd32i_branch || Kind == RD32I::fixup_rd32i_jal) &&
        Target.isAbsolute()) {
      // A forward absolute symbol supplies a displacement like an immediate.
      Value = Target.getConstant();
      return true;
    }
    return std::nullopt;
  }

  void applyFixup(const MCFragment &F, const MCFixup &Fixup,
                  const MCValue &Target, uint8_t *Data, uint64_t Value,
                  bool IsResolved) override {
    const MCFixupKind Kind = Fixup.getKind();
    const bool IsControlTransfer =
        Kind == RD32I::fixup_rd32i_branch || Kind == RD32I::fixup_rd32i_jal;
    const bool IsAddress =
        Kind == RD32I::fixup_rd32i_hi20 || Kind == RD32I::fixup_rd32i_lo12;
    if (!IsResolved) {
      if (!IsControlTransfer && !IsAddress && Kind != FK_Data_4) {
        getContext().reportError(Fixup.getLoc(),
                                 "unsupported RD32I relocation");
        return;
      }
      if ((IsControlTransfer || IsAddress) && Target.getSubSym()) {
        getContext().reportError(Fixup.getLoc(),
                                 "expected a symbol with an optional addend");
        return;
      }
      maybeAddReloc(F, Fixup, Target, Value, IsResolved);
      // RD32I uses RELA. The addend lives in the relocation entry.
      return;
    }

    if (IsControlTransfer) {
      const uint32_t Field = RD32I::encodePCRelativeOffset(
          getContext(), Fixup.getLoc(), static_cast<int64_t>(Value),
          static_cast<RD32I::Fixups>(Kind));
      const uint32_t Bits = Kind == RD32I::fixup_rd32i_branch
                                ? ((Field & 0x1f) << 7) | ((Field >> 5) << 25)
                                : Field << 12;
      const uint32_t Inst = support::endian::read32le(Data);
      support::endian::write32le(Data, Inst | Bits);
      return;
    }

    if (IsAddress) {
      const uint32_t Address = Value;
      const uint32_t Bits = Kind == RD32I::fixup_rd32i_hi20
                                ? (Address + 0x800u) & 0xfffff000u
                                : Address << 20;
      const uint32_t Inst = support::endian::read32le(Data);
      support::endian::write32le(Data, Inst | Bits);
      return;
    }

    const auto Info = getFixupKindInfo(Kind);
    assert(Info.TargetSize <= 64 && Info.TargetSize % 8 == 0 &&
           "expected a generic byte-sized fixup");
    for (unsigned I = 0; I < Info.TargetSize / 8; ++I)
      Data[I] = static_cast<uint8_t>(Value >> (8 * I));
  }

  unsigned getMinimumNopSize() const override { return 4; }

  bool writeNopData(raw_ostream &OS, uint64_t Count,
                    const MCSubtargetInfo *) const override {
    if (Count % 4 != 0)
      return false;

    // addi r0, r0, 0
    for (uint64_t I = 0; I < Count; I += 4)
      support::endian::write<uint32_t>(OS, 0x00000003,
                                       llvm::endianness::little);
    return true;
  }
};
} // namespace

MCAsmBackend *llvm::createRD32IAsmBackend(const Target &,
                                          const MCSubtargetInfo &STI,
                                          const MCRegisterInfo &,
                                          const MCTargetOptions &) {
  return new RD32IAsmBackend(
      MCELFObjectTargetWriter::getOSABI(STI.getTargetTriple().getOS()));
}
