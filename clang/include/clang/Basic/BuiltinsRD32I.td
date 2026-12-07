//===--- BuiltinsRD32I.td - RISC-DOOM builtin functions --------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

include "clang/Basic/BuiltinsBase.td"

class RD32IBuiltin<string name, string prototype, string feature,
                   list<Attribute> attrs> : TargetBuiltin {
  let Spellings = ["__builtin_rd32i_d_" # name];
  let Prototype = prototype;
  let Features = feature;
  let Attributes = !listconcat([NoThrow], attrs);
}

def FixMul : RD32IBuiltin<"fixmul", "int(int, int)", "dfix", [Const]>;
def FixDiv : RD32IBuiltin<"fixdiv", "int(int, int)", "dfix", [Const]>;
def Spot : RD32IBuiltin<"spot", "unsigned int(unsigned int)", "dspot", [Const]>;
def LoadByteIndexed : RD32IBuiltin<"lbux", "unsigned int(void const *, unsigned int)",
                                   "dlbux", [Pure]>;
