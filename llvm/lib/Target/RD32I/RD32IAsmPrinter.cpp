//===-- RD32IAsmPrinter.cpp - RD32I assembly printer --------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "MCTargetDesc/RD32IMCTargetDesc.h"
#include "RD32I.h"
#include "TargetInfo/RD32ITargetInfo.h"
#include "llvm/CodeGen/AsmPrinter.h"
#include "llvm/CodeGen/MachineBasicBlock.h"
#include "llvm/CodeGen/MachineInstr.h"
#include "llvm/MC/MCExpr.h"
#include "llvm/MC/MCInst.h"
#include "llvm/MC/MCInstBuilder.h"
#include "llvm/MC/MCStreamer.h"
#include "llvm/MC/TargetRegistry.h"
#include "llvm/Support/Compiler.h"
#include "llvm/Support/ErrorHandling.h"

using namespace llvm;

namespace {
class RD32IAsmPrinter : public AsmPrinter {
public:
  static char ID;

  RD32IAsmPrinter(TargetMachine &TM, std::unique_ptr<MCStreamer> Streamer)
      : AsmPrinter(TM, std::move(Streamer), ID) {}

  StringRef getPassName() const override { return "RD32I Assembly Printer"; }
  void emitInstruction(const MachineInstr *MI) override;
};
} // namespace

char RD32IAsmPrinter::ID = 0;

INITIALIZE_PASS(RD32IAsmPrinter, "rd32i-asm-printer", "RD32I Assembly Printer",
                false, false)

void RD32IAsmPrinter::emitInstruction(const MachineInstr *MI) {
  if (MI->getOpcode() == RD32I::PseudoCALL) {
    const MachineOperand &Target = MI->getOperand(0);
    const MCSymbol *Symbol =
        Target.isGlobal() ? getSymbol(Target.getGlobal())
                          : GetExternalSymbolSymbol(Target.getSymbolName());
    const MCExpr *Expr = MCSymbolRefExpr::create(Symbol, OutContext);
    EmitToStreamer(*OutStreamer,
                   MCInstBuilder(RD32I::JAL).addReg(RD32I::R1).addExpr(Expr));
    return;
  }

  if (MI->getOpcode() == RD32I::PseudoCALLReg) {
    EmitToStreamer(*OutStreamer, MCInstBuilder(RD32I::JALR)
                                     .addReg(RD32I::R1)
                                     .addReg(MI->getOperand(0).getReg())
                                     .addImm(0));
    return;
  }

  if (MI->getOpcode() == RD32I::PseudoRET) {
    EmitToStreamer(*OutStreamer, MCInstBuilder(RD32I::JALR)
                                     .addReg(RD32I::R0)
                                     .addReg(RD32I::R1)
                                     .addImm(0));
    return;
  }

  if (MI->getOpcode() == RD32I::PseudoBR) {
    const MCExpr *Expr = MCSymbolRefExpr::create(
        MI->getOperand(0).getMBB()->getSymbol(), OutContext);
    EmitToStreamer(*OutStreamer,
                   MCInstBuilder(RD32I::JAL).addReg(RD32I::R0).addExpr(Expr));
    return;
  }

  if (MI->isPseudo() && MI->getOpcode() != RD32I::LA)
    reportFatalInternalError("unsupported RD32I pseudo instruction");

  MCInst Inst;
  Inst.setOpcode(MI->getOpcode());
  for (const MachineOperand &MO : MI->operands()) {
    if (MO.isReg()) {
      if (!MO.isImplicit())
        Inst.addOperand(MCOperand::createReg(MO.getReg()));
    } else if (MO.isImm()) {
      Inst.addOperand(MCOperand::createImm(MO.getImm()));
    } else if (MO.isMBB()) {
      Inst.addOperand(MCOperand::createExpr(
          MCSymbolRefExpr::create(MO.getMBB()->getSymbol(), OutContext)));
    } else if (MO.isGlobal()) {
      const MCExpr *Expr =
          MCSymbolRefExpr::create(getSymbol(MO.getGlobal()), OutContext);
      if (int64_t Offset = MO.getOffset())
        Expr = MCBinaryExpr::createAdd(
            Expr, MCConstantExpr::create(Offset, OutContext), OutContext);
      Inst.addOperand(MCOperand::createExpr(Expr));
    } else {
      reportFatalInternalError("unsupported RD32I machine operand");
    }
  }

  EmitToStreamer(*OutStreamer, Inst);
}

extern "C" LLVM_ABI LLVM_EXTERNAL_VISIBILITY void
LLVMInitializeRD32IAsmPrinter() {
  RegisterAsmPrinter<RD32IAsmPrinter> X(getTheRD32ITarget());
}
