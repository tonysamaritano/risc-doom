//===- RD32I.cpp ----------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "Symbols.h"
#include "Target.h"
#include "llvm/BinaryFormat/ELF.h"
#include "llvm/Support/Endian.h"

using namespace llvm;
using namespace llvm::ELF;
using namespace llvm::support::endian;
using namespace lld;
using namespace lld::elf;

namespace {
class RD32I final : public TargetInfo {
public:
  using TargetInfo::TargetInfo;

  RelExpr getRelExpr(RelType type, const Symbol &s,
                     const uint8_t *loc) const override {
    switch (type) {
    case R_RD32I_NONE:
      return R_NONE;
    case R_RD32I_32:
    case R_RD32I_HI20:
    case R_RD32I_LO12:
      return R_ABS;
    case R_RD32I_32_PCREL:
    case R_RD32I_BRANCH:
    case R_RD32I_JAL:
      return R_PC;
    default:
      Err(ctx) << getErrorLoc(ctx, loc) << "unknown relocation " << type
               << " against symbol " << &s;
      return R_NONE;
    }
  }

  void relocate(uint8_t *loc, const Relocation &rel,
                uint64_t val) const override {
    switch (rel.type) {
    case R_RD32I_NONE:
      return;
    case R_RD32I_32:
    case R_RD32I_32_PCREL:
      write32le(loc, val);
      return;
    case R_RD32I_HI20: {
      // Account for the sign extension in the matching ADDI.
      uint32_t hi = (static_cast<uint32_t>(val) + 0x800u) & 0xfffff000u;
      write32le(loc, (read32le(loc) & 0xfffu) | hi);
      return;
    }
    case R_RD32I_LO12:
      write32le(loc, (read32le(loc) & 0xfffffu) |
                         (static_cast<uint32_t>(val) << 20));
      return;
    case R_RD32I_BRANCH:
    case R_RD32I_JAL: {
      // The PC wraps at 32 bits. Both fields count signed halfwords from P.
      checkAlignment(ctx, loc, val, 2, rel);
      bool branch = rel.type == R_RD32I_BRANCH;
      checkInt(ctx, loc, SignExtend64<32>(val), branch ? 13 : 21, rel);
      uint32_t field = static_cast<uint32_t>(val) >> 1;
      uint32_t inst = read32le(loc);
      if (branch)
        inst = (inst & ~0xfe000f80U) | ((field & 0x1f) << 7) |
               ((field & 0xfe0) << 20);
      else
        inst = (inst & 0xfff) | (field << 12);
      write32le(loc, inst);
      return;
    }
    default:
      llvm_unreachable("unexpected RD32I relocation");
    }
  }
};
} // namespace

void elf::setRD32ITargetInfo(Ctx &ctx) { ctx.target.reset(new RD32I(ctx)); }
