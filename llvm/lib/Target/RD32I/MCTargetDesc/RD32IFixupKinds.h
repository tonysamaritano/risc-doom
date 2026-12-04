//===-- RD32IFixupKinds.h - RD32I Fixup Kinds -------------------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIB_TARGET_RD32I_MCTARGETDESC_RD32IFIXUPKINDS_H
#define LLVM_LIB_TARGET_RD32I_MCTARGETDESC_RD32IFIXUPKINDS_H

#include "llvm/MC/MCFixup.h"

namespace llvm {
class MCContext;

namespace RD32I {
enum Fixups {
  fixup_rd32i_branch = FirstTargetFixupKind,
  fixup_rd32i_jal,
  fixup_rd32i_hi20,
  fixup_rd32i_lo12,
};

// Convert a signed byte displacement to the instruction's halfword field.
uint32_t encodePCRelativeOffset(MCContext &Ctx, SMLoc Loc, int64_t Offset,
                                Fixups Kind);
} // namespace RD32I
} // namespace llvm

#endif // LLVM_LIB_TARGET_RD32I_MCTARGETDESC_RD32IFIXUPKINDS_H
