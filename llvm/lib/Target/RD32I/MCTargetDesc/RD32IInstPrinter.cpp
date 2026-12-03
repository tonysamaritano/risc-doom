//===-- RD32IInstPrinter.cpp - Print RD32I instructions -------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "RD32IInstPrinter.h"
#include "RD32ICSR.h"
#include "RD32IMCTargetDesc.h"
#include "llvm/MC/MCAsmInfo.h"
#include "llvm/MC/MCInst.h"
#include "llvm/Support/raw_ostream.h"

using namespace llvm;

#define DEBUG_TYPE "asm-printer"

#include "RD32IGenAsmWriter.inc"

void RD32IInstPrinter::printInst(const MCInst *MI, uint64_t Address,
                                 StringRef Annot, const MCSubtargetInfo &STI,
                                 raw_ostream &OS) {
  printInstruction(MI, Address, OS);
  printAnnotation(OS, Annot);
}

void RD32IInstPrinter::printRegName(raw_ostream &OS, MCRegister Reg) {
  OS << getRegisterName(Reg);
}

void RD32IInstPrinter::printOperand(const MCInst *MI, unsigned OpNo,
                                    raw_ostream &OS) {
  const MCOperand &Operand = MI->getOperand(OpNo);
  if (Operand.isReg())
    printRegName(OS, Operand.getReg());
  else if (Operand.isImm())
    OS << formatImm(Operand.getImm());
  else
    MAI.printExpr(OS, *Operand.getExpr());
}

void RD32IInstPrinter::printOperand(const MCInst *MI, uint64_t Address,
                                    unsigned OpNo, raw_ostream &OS) {
  const MCOperand &Operand = MI->getOperand(OpNo);
  if (PrintBranchImmAsAddress && Operand.isImm()) {
    uint32_t Target = Address + Operand.getImm();
    OS << formatHex(static_cast<uint64_t>(Target));
  } else {
    printOperand(MI, OpNo, OS);
  }
}

void RD32IInstPrinter::printMemOperand(const MCInst *MI, unsigned OpNo,
                                       raw_ostream &OS) {
  printOperand(MI, OpNo + 1, OS);
  OS << '(';
  printOperand(MI, OpNo, OS);
  OS << ')';
}

void RD32IInstPrinter::printCSROperand(const MCInst *MI, unsigned OpNo,
                                       raw_ostream &OS) {
  int64_t Address = MI->getOperand(OpNo).getImm();
  assert(RD32I::isCSRAddress(Address));
  OS << RD32I::CSRNames[Address];
}
