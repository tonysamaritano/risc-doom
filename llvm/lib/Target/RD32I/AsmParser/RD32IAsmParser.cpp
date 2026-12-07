//===-- RD32IAsmParser.cpp - Parse RD32I assembly -------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "MCTargetDesc/RD32ICSR.h"
#include "MCTargetDesc/RD32IMCTargetDesc.h"
#include "TargetInfo/RD32ITargetInfo.h"
#include "llvm/ADT/STLExtras.h"
#include "llvm/ADT/SmallVector.h"
#include "llvm/MC/MCAsmInfo.h"
#include "llvm/MC/MCExpr.h"
#include "llvm/MC/MCInst.h"
#include "llvm/MC/MCInstBuilder.h"
#include "llvm/MC/MCInstrInfo.h"
#include "llvm/MC/MCParser/MCAsmParser.h"
#include "llvm/MC/MCParser/MCTargetAsmParser.h"
#include "llvm/MC/MCStreamer.h"
#include "llvm/MC/MCSubtargetInfo.h"
#include "llvm/MC/TargetRegistry.h"
#include "llvm/Support/Compiler.h"
#include "llvm/Support/Debug.h"
#include "llvm/Support/MathExtras.h"
#include "llvm/Support/raw_ostream.h"
#include <string>

using namespace llvm;

#define DEBUG_TYPE "rd32i-asm-parser"

namespace {

class RD32IOperand : public MCParsedAsmOperand {
  enum KindTy { Token, Register, Immediate, Memory } Kind;

  struct MemoryOperand {
    MCRegister Base;
    int64_t Offset;
  };

  union {
    StringRef Tok;
    MCRegister Reg;
    const MCExpr *Imm;
    MemoryOperand Mem;
  };

  SMLoc Start, End;

  bool getConstant(int64_t &Value) const {
    return isImm() && Imm->evaluateAsAbsolute(Value);
  }

  template <unsigned Bits> bool isPCRelativeTarget() const {
    if (!isImm())
      return false;
    int64_t Value;
    return !getConstant(Value) || (isInt<Bits>(Value) && Value % 2 == 0);
  }

public:
  RD32IOperand(StringRef Tok, SMLoc Loc)
      : Kind(Token), Tok(Tok), Start(Loc), End(Loc) {}
  RD32IOperand(MCRegister Reg, SMLoc Start, SMLoc End)
      : Kind(Register), Reg(Reg), Start(Start), End(End) {}
  RD32IOperand(const MCExpr *Imm, SMLoc Start, SMLoc End)
      : Kind(Immediate), Imm(Imm), Start(Start), End(End) {}
  RD32IOperand(MCRegister Base, int64_t Offset, SMLoc Start, SMLoc End)
      : Kind(Memory), Mem{Base, Offset}, Start(Start), End(End) {}

  bool isToken() const override { return Kind == Token; }
  bool isReg() const override { return Kind == Register; }
  bool isImm() const override { return Kind == Immediate; }
  bool isMem() const override { return Kind == Memory; }
  StringRef getToken() const {
    assert(isToken());
    return Tok;
  }
  MCRegister getReg() const override {
    assert(isReg());
    return Reg;
  }
  SMLoc getStartLoc() const override { return Start; }
  SMLoc getEndLoc() const override { return End; }

  bool isSImm12() const {
    int64_t Value;
    return getConstant(Value) && isInt<12>(Value);
  }

  bool isUImm5() const {
    int64_t Value;
    return getConstant(Value) && isUInt<5>(Value);
  }

  bool isUImm20() const {
    int64_t Value;
    return getConstant(Value) && isUInt<20>(Value);
  }

  bool isLiImm() const {
    int64_t Value;
    return getConstant(Value) && (isInt<32>(Value) || isUInt<32>(Value));
  }

  bool isAddress() const {
    int64_t Value;
    return isImm() && (!getConstant(Value) || isLiImm());
  }

  bool isBranchTarget() const { return isPCRelativeTarget<13>(); }
  bool isJumpTarget() const { return isPCRelativeTarget<21>(); }

  bool isCSRRead() const {
    int64_t Value;
    return getConstant(Value) && RD32I::isCSRAddress(Value);
  }

  bool isCSRWrite() const {
    int64_t Value;
    return getConstant(Value) && RD32I::isWritableCSR(Value);
  }

  void addRegOperands(MCInst &Inst, unsigned N) const {
    assert(isReg() && N == 1);
    Inst.addOperand(MCOperand::createReg(Reg));
  }

  void addImmOperands(MCInst &Inst, unsigned N) const {
    assert(isImm() && N == 1);
    int64_t Value;
    if (getConstant(Value))
      Inst.addOperand(MCOperand::createImm(Value));
    else
      Inst.addOperand(MCOperand::createExpr(Imm));
  }

  void addMemOperands(MCInst &Inst, unsigned N) const {
    assert(isMem() && N == 2);
    Inst.addOperand(MCOperand::createReg(Mem.Base));
    Inst.addOperand(MCOperand::createImm(Mem.Offset));
  }

  void print(raw_ostream &OS, const MCAsmInfo &MAI) const override {
    switch (Kind) {
    case Token:
      OS << Tok;
      break;
    case Register:
      OS << "register " << Reg.id();
      break;
    case Immediate:
      MAI.printExpr(OS, *Imm);
      break;
    case Memory:
      OS << Mem.Offset << "(register " << Mem.Base.id() << ')';
      break;
    }
  }
};

class RD32IAsmParser : public MCTargetAsmParser {
  bool parseInstruction(ParseInstructionInfo &Info, StringRef Name,
                        SMLoc NameLoc, OperandVector &Operands) override;
  bool parseRegister(MCRegister &Reg, SMLoc &Start, SMLoc &End) override;
  ParseStatus tryParseRegister(MCRegister &Reg, SMLoc &Start,
                               SMLoc &End) override;
  bool matchAndEmitInstruction(SMLoc Loc, unsigned &Opcode,
                               OperandVector &Operands, MCStreamer &Out,
                               uint64_t &ErrorInfo,
                               bool MatchingInlineAsm) override;

  bool parseOperand(OperandVector &Operands, StringRef Mnemonic);
  ParseStatus parseImmediate(OperandVector &Operands);
  ParseStatus parseMemOperand(OperandVector &Operands);
  ParseStatus parseCSROperand(OperandVector &Operands);
  void emitLoadImmediate(const MCInst &Inst, MCStreamer &Out);

public:
  enum OperandDiagnostic {
    Match_FirstTargetMatch = FIRST_TARGET_MATCH_RESULT_TY,
#define GET_OPERAND_DIAGNOSTIC_TYPES
#include "RD32IGenAsmMatcher.inc"
  };

private:
#define GET_ASSEMBLER_HEADER
#include "RD32IGenAsmMatcher.inc"

public:
  RD32IAsmParser(const MCSubtargetInfo &STI, MCAsmParser &Parser,
                 const MCInstrInfo &MII)
      : MCTargetAsmParser(STI, MII) {
    MCAsmParserExtension::Initialize(Parser);
    setAvailableFeatures(ComputeAvailableFeatures(STI.getFeatureBits()));
  }
};

} // namespace

#define GET_REGISTER_MATCHER
#define GET_SUBTARGET_FEATURE_NAME
#define GET_MATCHER_IMPLEMENTATION
#include "RD32IGenAsmMatcher.inc"

ParseStatus RD32IAsmParser::tryParseRegister(MCRegister &Reg, SMLoc &Start,
                                             SMLoc &End) {
  const AsmToken &Tok = getTok();
  if (Tok.isNot(AsmToken::Identifier))
    return ParseStatus::NoMatch;

  StringRef Name = Tok.getIdentifier();
  Reg = MatchRegisterName(Name);
  if (!Reg)
    Reg = MatchRegisterAltName(Name);
  if (!Reg)
    return ParseStatus::NoMatch;

  Start = Tok.getLoc();
  End = Tok.getEndLoc();
  Lex();
  return ParseStatus::Success;
}

bool RD32IAsmParser::parseRegister(MCRegister &Reg, SMLoc &Start, SMLoc &End) {
  if (!tryParseRegister(Reg, Start, End).isSuccess())
    return TokError("expected register r0-r31 or sp");
  return false;
}

ParseStatus RD32IAsmParser::parseMemOperand(OperandVector &Operands) {
  SMLoc Start = getTok().getLoc();
  int64_t Offset;
  if (getParser().parseAbsoluteExpression(Offset))
    return ParseStatus::Failure;
  if (!isInt<12>(Offset))
    return Error(Start, "memory offset must be in the range [-2048, 2047]");
  if (parseToken(AsmToken::LParen, "expected '(' before base register"))
    return ParseStatus::Failure;

  MCRegister Base;
  SMLoc RegStart, RegEnd;
  if (parseRegister(Base, RegStart, RegEnd))
    return ParseStatus::Failure;
  SMLoc End = getTok().getEndLoc();
  if (getParser().parseRParen())
    return ParseStatus::Failure;

  Operands.push_back(std::make_unique<RD32IOperand>(Base, Offset, Start, End));
  return ParseStatus::Success;
}

ParseStatus RD32IAsmParser::parseCSROperand(OperandVector &Operands) {
  const AsmToken &Tok = getTok();
  if (Tok.is(AsmToken::Identifier)) {
    for (auto [Address, Name] : enumerate(RD32I::CSRNames)) {
      if (Tok.getIdentifier() == Name) {
        const MCExpr *Expr = MCConstantExpr::create(Address, getContext());
        Operands.push_back(std::make_unique<RD32IOperand>(Expr, Tok.getLoc(),
                                                          Tok.getEndLoc()));
        Lex();
        return ParseStatus::Success;
      }
    }
  }
  return parseImmediate(Operands);
}

ParseStatus RD32IAsmParser::parseImmediate(OperandVector &Operands) {
  SMLoc Start = getTok().getLoc();
  SMLoc End;
  const MCExpr *Expr;
  if (getParser().parseExpression(Expr, End))
    return ParseStatus::Failure;
  Operands.push_back(std::make_unique<RD32IOperand>(Expr, Start, End));
  return ParseStatus::Success;
}

bool RD32IAsmParser::parseOperand(OperandVector &Operands, StringRef Mnemonic) {
  ParseStatus Result = MatchOperandParserImpl(Operands, Mnemonic);
  if (!Result.isNoMatch())
    return Result.isFailure();

  MCRegister Reg;
  SMLoc Start, End;
  if (tryParseRegister(Reg, Start, End).isSuccess()) {
    Operands.push_back(std::make_unique<RD32IOperand>(Reg, Start, End));
    return false;
  }

  return parseImmediate(Operands).isFailure();
}

bool RD32IAsmParser::parseInstruction(ParseInstructionInfo &Info,
                                      StringRef Name, SMLoc NameLoc,
                                      OperandVector &Operands) {
  Operands.push_back(std::make_unique<RD32IOperand>(Name, NameLoc));
  if (parseOptionalToken(AsmToken::EndOfStatement))
    return false;

  do {
    if (parseOperand(Operands, Name))
      return true;
  } while (parseOptionalToken(AsmToken::Comma));

  return parseEOL();
}

void RD32IAsmParser::emitLoadImmediate(const MCInst &Inst, MCStreamer &Out) {
  MCRegister Dest = Inst.getOperand(0).getReg();
  uint32_t Value = Inst.getOperand(1).getImm();
  int64_t Low = SignExtend64<12>(Value);
  auto Emit = [&](MCInst Part) {
    Part.setLoc(Inst.getLoc());
    Out.emitInstruction(Part, getSTI());
  };

  if (static_cast<uint32_t>(Low) == Value) {
    Emit(MCInstBuilder(RD32I::ADDI).addReg(Dest).addReg(RD32I::R0).addImm(Low));
    return;
  }

  // Round up the upper immediate when ADDI will use a negative low part.
  uint32_t Upper = (Value + 0x800u) >> 12;
  Emit(MCInstBuilder(RD32I::LUI).addReg(Dest).addImm(Upper));
  if (Low != 0)
    Emit(MCInstBuilder(RD32I::ADDI).addReg(Dest).addReg(Dest).addImm(Low));
}

bool RD32IAsmParser::matchAndEmitInstruction(SMLoc Loc, unsigned &Opcode,
                                             OperandVector &Operands,
                                             MCStreamer &Out,
                                             uint64_t &ErrorInfo,
                                             bool MatchingInlineAsm) {
  MCInst Inst;
  FeatureBitset MissingFeatures;
  unsigned Result = MatchInstructionImpl(Operands, Inst, ErrorInfo,
                                         MissingFeatures, MatchingInlineAsm);
  SMLoc OperandLoc =
      ErrorInfo < Operands.size() ? Operands[ErrorInfo]->getStartLoc() : Loc;
  switch (Result) {
  case Match_Success:
    Opcode = Inst.getOpcode();
    Inst.setLoc(Loc);
    if (Opcode == RD32I::LI)
      emitLoadImmediate(Inst, Out);
    else
      Out.emitInstruction(Inst, getSTI());
    return false;
  case Match_MnemonicFail:
    return Error(Loc, "invalid instruction mnemonic");
  case Match_MissingFeature: {
    std::string Message;
    raw_string_ostream OS(Message);
    OS << "instruction requires ";
    interleaveComma(MissingFeatures, OS, [&](unsigned Feature) {
      OS << getSubtargetFeatureName(Feature);
    });
    return Error(Loc, Message);
  }
  case Match_InvalidSImm12:
    return Error(OperandLoc,
                 "expected an integer constant in the range [-2048, 2047]");
  case Match_InvalidUImm5:
    return Error(OperandLoc, "shift amount must be an integer constant in the "
                             "range [0, 31]");
  case Match_InvalidUImm20:
    return Error(OperandLoc, "upper immediate must be an integer constant in "
                             "the range [0, 1048575]");
  case Match_InvalidLiImm:
    return Error(OperandLoc, "expected a 32-bit integer constant");
  case Match_InvalidAddress:
    return Error(OperandLoc, "expected a symbol or a 32-bit address");
  case Match_InvalidBranchTarget:
    return Error(OperandLoc,
                 "branch displacement must be even and in the range "
                 "[-4096, 4094] bytes");
  case Match_InvalidJumpTarget:
    return Error(OperandLoc, "jump displacement must be even and in the range "
                             "[-1048576, 1048574] bytes");
  case Match_InvalidCSRRead:
    return Error(OperandLoc, "expected a CSR name or an address in [0, 4]");
  case Match_InvalidCSRWrite:
    return Error(OperandLoc, "expected a writable CSR (trap_vector, trap_pc, "
                             "or interrupt_enable)");
  case Match_InvalidMem:
    return Error(OperandLoc,
                 "expected memory operand in offset(register) form");
  case Match_InvalidOperand:
    if (ErrorInfo != ~0ULL && ErrorInfo >= Operands.size())
      return Error(Loc, "too few operands for instruction");
    return Error(OperandLoc, "invalid operand for instruction");
  default:
    llvm_unreachable("unhandled RD32I assembly match result");
  }
}

extern "C" LLVM_EXTERNAL_VISIBILITY void LLVMInitializeRD32IAsmParser() {
  RegisterMCAsmParser<RD32IAsmParser> X(getTheRD32ITarget());
}
