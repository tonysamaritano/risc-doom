//===--- RD32I.cpp - RISC-DOOM target info -------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "RD32I.h"
#include "clang/Basic/MacroBuilder.h"

using namespace clang;
using namespace clang::targets;

#define GET_BUILTIN_STR_TABLE
#include "clang/Basic/BuiltinsRD32I.inc"
#undef GET_BUILTIN_STR_TABLE

static constexpr Builtin::Info BuiltinInfos[] = {
#define GET_BUILTIN_INFOS
#include "clang/Basic/BuiltinsRD32I.inc"
#undef GET_BUILTIN_INFOS
};

void RD32ITargetInfo::getTargetDefines(const LangOptions &,
                                       MacroBuilder &Builder) const {
  Builder.defineMacro("__rd32i__");
  const auto &Features = getTargetOpts().FeatureMap;
  if (Features.lookup("m"))
    Builder.defineMacro("__rd32im__");
  if (Features.lookup("dfix"))
    Builder.defineMacro("__rd32i_dfix__");
  if (Features.lookup("dspot"))
    Builder.defineMacro("__rd32i_dspot__");
  if (Features.lookup("dlbux"))
    Builder.defineMacro("__rd32i_dlbux__");
}

llvm::SmallVector<Builtin::InfosShard>
RD32ITargetInfo::getTargetBuiltins() const {
  return {{&BuiltinStrings, BuiltinInfos}};
}

ArrayRef<const char *> RD32ITargetInfo::getGCCRegNames() const {
  static const char *const Names[] = {
      "r0",  "r1",  "r2",  "r3",  "r4",  "r5",  "r6",  "r7",
      "r8",  "r9",  "r10", "r11", "r12", "r13", "r14", "r15",
      "r16", "r17", "r18", "r19", "r20", "r21", "r22", "r23",
      "r24", "r25", "r26", "r27", "r28", "r29", "r30", "r31"};
  return Names;
}

ArrayRef<TargetInfo::GCCRegAlias> RD32ITargetInfo::getGCCRegAliases() const {
  static const GCCRegAlias Aliases[] = {{{"sp"}, "r2"}};
  return Aliases;
}
