//===-- RD32ICSR.h - RD32I control/status registers -------------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIB_TARGET_RD32I_MCTARGETDESC_RD32ICSR_H
#define LLVM_LIB_TARGET_RD32I_MCTARGETDESC_RD32ICSR_H

#include "llvm/ADT/StringRef.h"
#include <array>
#include <cstdint>

namespace llvm::RD32I {

inline constexpr std::array<StringLiteral, 5> CSRNames = {
    "trap_vector", "trap_pc", "trap_cause", "trap_value", "interrupt_enable"};

inline bool isCSRAddress(int64_t Address) {
  return Address >= 0 && static_cast<uint64_t>(Address) < CSRNames.size();
}

inline bool isWritableCSR(int64_t Address) {
  return Address == 0 || Address == 1 || Address == 4;
}

} // namespace llvm::RD32I

#endif // LLVM_LIB_TARGET_RD32I_MCTARGETDESC_RD32ICSR_H
