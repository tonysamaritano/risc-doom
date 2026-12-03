//===-- RD32IRegisterInfo.td - RISC-DOOM registers ----------*- tablegen -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

class RD32IReg<bits<5> encoding, string name, list<string> aliases = []>
    : Register<name, aliases> {
  let Namespace = "RD32I";
  let HWEncoding{4-0} = encoding;
}

foreach i = 0-31 in {
  def R#i : RD32IReg<i, "r"#i, !if(!eq(i, 2), ["sp"], [])>,
            DwarfRegNum<[i]>;
}

def GPR : RegisterClass<"RD32I", [i32], 32, (sequence "R%i", 0, 31)>;
