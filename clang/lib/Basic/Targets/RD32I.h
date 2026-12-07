//===--- RD32I.h - RISC-DOOM target info -----------------------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_CLANG_LIB_BASIC_TARGETS_RD32I_H
#define LLVM_CLANG_LIB_BASIC_TARGETS_RD32I_H

#include "clang/Basic/TargetInfo.h"
#include "llvm/Support/Compiler.h"

namespace clang::targets {

class LLVM_LIBRARY_VISIBILITY RD32ITargetInfo : public TargetInfo {
public:
  RD32ITargetInfo(const llvm::Triple &Triple, const TargetOptions &)
      : TargetInfo(Triple) {
    LongLongAlign = 32;
    HasMustTail = false;
    TLSSupported = false;
    VLASupported = false;
    resetDataLayout();
  }

  void getTargetDefines(const LangOptions &Opts,
                        MacroBuilder &Builder) const override;

  bool isValidFeatureName(StringRef Feature) const override {
    return Feature == "m" || Feature == "dfix" || Feature == "dspot" ||
           Feature == "dlbux";
  }

  ArrayRef<const char *> getGCCRegNames() const override;
  ArrayRef<GCCRegAlias> getGCCRegAliases() const override;

  llvm::SmallVector<Builtin::InfosShard> getTargetBuiltins() const override;

  BuiltinVaListKind getBuiltinVaListKind() const override {
    return TargetInfo::VoidPtrBuiltinVaList;
  }

  bool validateAsmConstraint(const char *&, ConstraintInfo &) const override {
    return false;
  }

  std::string_view getClobbers() const override { return ""; }
};

} // namespace clang::targets

#endif // LLVM_CLANG_LIB_BASIC_TARGETS_RD32I_H
