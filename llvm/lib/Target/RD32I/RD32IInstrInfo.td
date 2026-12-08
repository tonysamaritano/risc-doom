//===-- RD32IInstrInfo.td - RISC-DOOM instructions ----------*- tablegen -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

def rd32i_ret_glue : SDNode<"RD32IISD::RET_GLUE", SDTNone,
                           [SDNPHasChain, SDNPOptInGlue, SDNPVariadic]>;

def SDT_RD32ICall : SDTypeProfile<0, -1, [SDTCisVT<0, i32>]>;
def rd32i_call : SDNode<"RD32IISD::CALL", SDT_RD32ICall,
                       [SDNPHasChain, SDNPOptInGlue, SDNPOutGlue, SDNPVariadic]>;
def SDT_RD32ICallSeqStart : SDCallSeqStart<[SDTCisVT<0, i32>, SDTCisVT<1, i32>]>;
def SDT_RD32ICallSeqEnd : SDCallSeqEnd<[SDTCisVT<0, i32>, SDTCisVT<1, i32>]>;
def rd32i_callseq_start : SDNode<"ISD::CALLSEQ_START", SDT_RD32ICallSeqStart,
                                [SDNPHasChain, SDNPOutGlue]>;
def rd32i_callseq_end : SDNode<"ISD::CALLSEQ_END", SDT_RD32ICallSeqEnd,
                              [SDNPHasChain, SDNPOptInGlue, SDNPOutGlue]>;
def rd32i_mulhsu : SDNode<"RD32IISD::MULHSU", SDTIntBinOp>;

class RD32IImmAsmOperand<string name> : AsmOperandClass {
  let Name = name;
  let RenderMethod = "addImmOperands";
  let DiagnosticType = "Invalid"#name;
}

class RD32IImmOperand<string name, ValueType type = i32> : Operand<type> {
  let ParserMatchClass = RD32IImmAsmOperand<name>;
  let OperandType = "OPERAND_IMMEDIATE";
}

def SImm12 : RD32IImmOperand<"SImm12"> {
  let DecoderMethod = "decodeSImm12";
}

def UImm5 : RD32IImmOperand<"UImm5">;
def UImm20 : RD32IImmOperand<"UImm20">;
def LiImm : RD32IImmOperand<"LiImm">;

def simm12 : ImmLeaf<i32, [{ return isInt<12>(Imm); }]>;
def uimm5 : ImmLeaf<i32, [{ return isUInt<5>(Imm); }]>;

class RD32IPCTargetAsmOperand<string name> : RD32IImmAsmOperand<name> {
  let ParserMethod = "parseImmediate";
}

class RD32IPCTarget<string name> : RD32IImmOperand<name, OtherVT> {
  let ParserMatchClass = RD32IPCTargetAsmOperand<name>;
  let EncoderMethod = "get"#name#"OpValue";
  let DecoderMethod = "decode"#name;
  let OperandType = "OPERAND_PCREL";
}

def BranchTarget : RD32IPCTarget<"BranchTarget">;
def JumpTarget : RD32IPCTarget<"JumpTarget">;

class CSRAsmOperand<string name> : RD32IImmAsmOperand<name> {
  let ParserMethod = "parseCSROperand";
}

class CSROperand<string name> : Operand<i32> {
  let ParserMatchClass = CSRAsmOperand<name>;
  let OperandType = "OPERAND_IMMEDIATE";
  let PrintMethod = "printCSROperand";
}

def CSRRead : CSROperand<"CSRRead"> {
  let DecoderMethod = "decodeCSRRead";
}
def CSRWrite : CSROperand<"CSRWrite"> {
  let DecoderMethod = "decodeCSRWrite";
}

def MemAsmOperand : AsmOperandClass {
  let Name = "Mem";
  let ParserMethod = "parseMemOperand";
  let DiagnosticType = "InvalidMem";
}

def Mem : Operand<i32> {
  let ParserMatchClass = MemAsmOperand;
  let MIOperandInfo = (ops GPR:$base, SImm12:$offset);
  let OperandType = "OPERAND_MEMORY";
  let PrintMethod = "printMemOperand";
}

def AddrRegImm : ComplexPattern<iPTR, 2, "selectAddrRegImm">;
def AddrRegReg : PatFrag<(ops node:$base, node:$offset),
                         (add_like node:$base, node:$offset), [{
  return N->hasOneUse() && !isa<ConstantSDNode>(N->getOperand(0)) &&
         !isa<ConstantSDNode>(N->getOperand(1));
}]>;

class RD32IInst<dag outs, dag ins, string asmstr> : Instruction {
  let Namespace = "RD32I";
  let SchedRW = [WriteRDALU];
  let OutOperandList = outs;
  let InOperandList = ins;
  let AsmString = asmstr;
  let Size = 4;
  let hasSideEffects = 0;
  let mayLoad = 0;
  let mayStore = 0;
}

class RD32IEncoding<bits<6> family, dag outs, dag ins, string asmstr>
    : RD32IInst<outs, ins, asmstr> {
  field bits<32> Inst;
  field bits<32> SoftFail = 0;
  let Inst{6-1} = family;
  let Inst{0} = 1;
}

class RD32IRegALU<bits<7> upper, bits<3> op, string mnemonic, bits<6> family = 0>
    : RD32IEncoding<family, (outs GPR:$rd), (ins GPR:$rs1, GPR:$rs2),
                    mnemonic#"\t$rd, $rs1, $rs2"> {
  bits<5> rd;
  bits<5> rs1;
  bits<5> rs2;
  let Inst{31-25} = upper;
  let Inst{24-20} = rs2;
  let Inst{19-15} = rs1;
  let Inst{14-12} = op;
  let Inst{11-7} = rd;
}

def ADD : RD32IRegALU<0, 0, "add"> {
  let isCommutable = 1;
  let Pattern = [(set GPR:$rd, (add_like GPR:$rs1, GPR:$rs2))];
}

def SUB  : RD32IRegALU<0, 1, "sub">;
def AND  : RD32IRegALU<0, 2, "and">;
def OR   : RD32IRegALU<0, 3, "or">;
def XOR  : RD32IRegALU<0, 4, "xor">;
def SLL  : RD32IRegALU<0, 5, "sll">;
def SRL  : RD32IRegALU<0, 6, "srl">;
def SRA  : RD32IRegALU<0, 7, "sra">;
def SLT  : RD32IRegALU<1, 0, "slt">;
def SLTU : RD32IRegALU<1, 1, "sltu">;

class RD32IMRegALU<bits<3> op, string mnemonic, SDNode node,
                   bit commutable = 0>
    : RD32IRegALU<0, op, mnemonic, 48> {
  let Predicates = [HasM];
  let isCommutable = commutable;
  let Pattern = [(set GPR:$rd, (node GPR:$rs1, GPR:$rs2))];
}

let SchedRW = [WriteRDMul] in {
  def MUL    : RD32IMRegALU<0, "mul", mul, 1>;
  def MULH   : RD32IMRegALU<1, "mulh", mulhs, 1>;
  def MULHSU : RD32IMRegALU<2, "mulhsu", rd32i_mulhsu>;
  def MULHU  : RD32IMRegALU<3, "mulhu", mulhu, 1>;
}
let SchedRW = [WriteRDDiv] in {
  def DIV    : RD32IMRegALU<4, "div", sdiv>;
  def DIVU   : RD32IMRegALU<5, "divu", udiv>;
  def REM    : RD32IMRegALU<6, "rem", srem>;
  def REMU   : RD32IMRegALU<7, "remu", urem>;
}

def D_FIXMUL : RD32IRegALU<0, 0, "d.fixmul", 49> {
  let SchedRW = [WriteRDMul];
  let Predicates = [HasDFix];
  let isCommutable = 1;
  let Pattern = [(set GPR:$rd, (int_rd32i_d_fixmul GPR:$rs1, GPR:$rs2))];
}

def D_FIXDIV : RD32IRegALU<0, 1, "d.fixdiv", 49> {
  let SchedRW = [WriteRDDiv];
  let Predicates = [HasDFix];
  let Pattern = [(set GPR:$rd, (int_rd32i_d_fixdiv GPR:$rs1, GPR:$rs2))];
}

def D_SPOT : RD32IEncoding<49, (outs GPR:$rd), (ins GPR:$rs1),
                           "d.spot\t$rd, $rs1"> {
  bits<5> rd;
  bits<5> rs1;
  let Inst{31-20} = 0;
  let Inst{19-15} = rs1;
  let Inst{14-12} = 2;
  let Inst{11-7} = rd;
  let Predicates = [HasDSpot];
  let Pattern = [(set GPR:$rd, (int_rd32i_d_spot GPR:$rs1))];
}

let Predicates = [HasDSpot] in
def : Pat<(or (and (srl GPR:$rs1, 4), 4032), (srl GPR:$rs1, 26)),
          (D_SPOT GPR:$rs1)>;

def D_LBUX : RD32IRegALU<0, 3, "d.lbux", 49> {
  let Predicates = [HasDLbux];
  let mayLoad = 1;
  let SchedRW = [WriteRDLoad];
  let isCommutable = 1;
  let Pattern = [(set GPR:$rd, (int_rd32i_d_lbux GPR:$rs1, GPR:$rs2))];
}

class RD32IRegImm<bits<6> family, bits<3> op, dag ins, string asmstr>
    : RD32IEncoding<family, (outs GPR:$rd), ins, asmstr> {
  bits<5> rd;
  bits<5> rs1;
  bits<12> imm;
  let Inst{31-20} = imm;
  let Inst{19-15} = rs1;
  let Inst{14-12} = op;
  let Inst{11-7} = rd;
}

class RD32IImmALU<bits<6> family, bits<3> op, string mnemonic>
    : RD32IRegImm<family, op, (ins GPR:$rs1, SImm12:$imm),
                  mnemonic#"\t$rd, $rs1, $imm">;

def ADDI : RD32IImmALU<1, 0, "addi">;
def ANDI : RD32IImmALU<1, 2, "andi">;
def ORI  : RD32IImmALU<1, 3, "ori">;
def XORI : RD32IImmALU<1, 4, "xori">;

class RD32IShiftImm<bits<3> op, string mnemonic>
    : RD32IRegImm<1, op, (ins GPR:$rs1, UImm5:$imm),
                  mnemonic#"\t$rd, $rs1, $imm"> {
  let Inst{31-25} = 0;
}

def SLLI : RD32IShiftImm<5, "slli">;
def SRLI : RD32IShiftImm<6, "srli">;
def SRAI : RD32IShiftImm<7, "srai">;

def : Pat<(add_like GPR:$base, simm12:$offset), (ADDI GPR:$base, simm12:$offset)>;
def : Pat<(and GPR:$src, simm12:$mask), (ANDI GPR:$src, simm12:$mask)>;
def : Pat<(shl GPR:$src, uimm5:$shift), (SLLI GPR:$src, uimm5:$shift)>;
def : Pat<(shl GPR:$src, GPR:$shift), (SLL GPR:$src, GPR:$shift)>;

def : Pat<(sub GPR:$a, GPR:$b), (SUB GPR:$a, GPR:$b)>;
def : Pat<(and GPR:$a, GPR:$b), (AND GPR:$a, GPR:$b)>;
def : Pat<(or GPR:$a, GPR:$b), (OR GPR:$a, GPR:$b)>;
def : Pat<(xor GPR:$a, GPR:$b), (XOR GPR:$a, GPR:$b)>;
def : Pat<(srl GPR:$a, GPR:$b), (SRL GPR:$a, GPR:$b)>;
def : Pat<(sra GPR:$a, GPR:$b), (SRA GPR:$a, GPR:$b)>;
def : Pat<(or GPR:$a, simm12:$b), (ORI GPR:$a, simm12:$b)>;
def : Pat<(xor GPR:$a, simm12:$b), (XORI GPR:$a, simm12:$b)>;
def : Pat<(srl GPR:$a, uimm5:$b), (SRLI GPR:$a, uimm5:$b)>;
def : Pat<(sra GPR:$a, uimm5:$b), (SRAI GPR:$a, uimm5:$b)>;
def : Pat<(setlt GPR:$a, GPR:$b), (SLT GPR:$a, GPR:$b)>;
def : Pat<(setgt GPR:$a, GPR:$b), (SLT GPR:$b, GPR:$a)>;
def : Pat<(setult GPR:$a, GPR:$b), (SLTU GPR:$a, GPR:$b)>;
def : Pat<(setugt GPR:$a, GPR:$b), (SLTU GPR:$b, GPR:$a)>;
def : Pat<(setge GPR:$a, GPR:$b), (XORI (SLT GPR:$a, GPR:$b), 1)>;
def : Pat<(setle GPR:$a, GPR:$b), (XORI (SLT GPR:$b, GPR:$a), 1)>;
def : Pat<(setuge GPR:$a, GPR:$b), (XORI (SLTU GPR:$a, GPR:$b), 1)>;
def : Pat<(setule GPR:$a, GPR:$b), (XORI (SLTU GPR:$b, GPR:$a), 1)>;
def : Pat<(setne GPR:$a, GPR:$b), (SLTU R0, (XOR GPR:$a, GPR:$b))>;
def : Pat<(seteq GPR:$a, GPR:$b), (XORI (SLTU R0, (XOR GPR:$a, GPR:$b)), 1)>;

class RD32IUpper<bits<6> family, Operand immType, string mnemonic>
    : RD32IEncoding<family, (outs GPR:$rd), (ins immType:$imm),
                    mnemonic#"\t$rd, $imm"> {
  bits<5> rd;
  bits<20> imm;
  let Inst{31-12} = imm;
  let Inst{11-7} = rd;
}

def LUI   : RD32IUpper<2, UImm20, "lui">;
def AUIPC : RD32IUpper<3, UImm20, "auipc">;

class RD32ILoad<bits<3> op, string mnemonic>
    : RD32IRegImm<4, op, (ins (Mem $rs1, $imm):$mem),
                  mnemonic#"\t$rd, $mem"> {
  let mayLoad = 1;
  let SchedRW = [WriteRDLoad];
}

def LB  : RD32ILoad<0, "lb">;
def LH  : RD32ILoad<1, "lh">;
def LW  : RD32ILoad<2, "lw">;
def LBU : RD32ILoad<3, "lbu">;
def LHU : RD32ILoad<4, "lhu">;

class RD32ISplitImm<bits<6> family, bits<3> op, dag ins, string asmstr>
    : RD32IEncoding<family, (outs), ins, asmstr> {
  bits<5> rs1;
  bits<5> rs2;
  bits<12> imm;
  let Inst{31-25} = imm{11-5};
  let Inst{24-20} = rs2;
  let Inst{19-15} = rs1;
  let Inst{14-12} = op;
  let Inst{11-7} = imm{4-0};
}

class RD32IStore<bits<3> op, string mnemonic>
    : RD32ISplitImm<5, op, (ins GPR:$rs2, (Mem $rs1, $imm):$mem),
                    mnemonic#"\t$rs2, $mem"> {
  let mayStore = 1;
  let SchedRW = [WriteRDStore];
}

def SB : RD32IStore<0, "sb">;
def SH : RD32IStore<1, "sh">;
def SW : RD32IStore<2, "sw">;

// Try folding the register add before matching any address as base plus zero.
let Predicates = [HasDLbux], AddedComplexity = 6 in {
def : Pat<(i32 (zextloadi8 (AddrRegReg GPR:$base, GPR:$offset))),
          (D_LBUX GPR:$base, GPR:$offset)>;
def : Pat<(i32 (extloadi8 (AddrRegReg GPR:$base, GPR:$offset))),
          (D_LBUX GPR:$base, GPR:$offset)>;
}

def : Pat<(i32 (sextloadi8 AddrRegImm:$addr)), (LB AddrRegImm:$addr)>;
def : Pat<(i32 (zextloadi8 AddrRegImm:$addr)), (LBU AddrRegImm:$addr)>;
def : Pat<(i32 (extloadi8 AddrRegImm:$addr)), (LBU AddrRegImm:$addr)>;
def : Pat<(i32 (sextloadi16 AddrRegImm:$addr)), (LH AddrRegImm:$addr)>;
def : Pat<(i32 (zextloadi16 AddrRegImm:$addr)), (LHU AddrRegImm:$addr)>;
def : Pat<(i32 (extloadi16 AddrRegImm:$addr)), (LHU AddrRegImm:$addr)>;
def : Pat<(truncstorei8 GPR:$src, AddrRegImm:$addr), (SB GPR:$src, AddrRegImm:$addr)>;
def : Pat<(truncstorei16 GPR:$src, AddrRegImm:$addr), (SH GPR:$src, AddrRegImm:$addr)>;
def : Pat<(i32 (load AddrRegImm:$addr)), (LW AddrRegImm:$addr)>;
def : Pat<(store (i32 GPR:$src), AddrRegImm:$addr),
          (SW GPR:$src, AddrRegImm:$addr)>;

class RD32IBranch<bits<3> op, string mnemonic>
    : RD32ISplitImm<6, op, (ins GPR:$rs1, GPR:$rs2, BranchTarget:$imm),
                    mnemonic#"\t$rs1, $rs2, $imm"> {
  let isBranch = 1;
  let isTerminator = 1;
}

def BEQ  : RD32IBranch<0, "beq">;
def BNE  : RD32IBranch<1, "bne">;
def BLT  : RD32IBranch<2, "blt">;
def BGE  : RD32IBranch<3, "bge">;
def BLTU : RD32IBranch<4, "bltu">;
def BGEU : RD32IBranch<5, "bgeu">;

def : Pat<(brcc SETEQ, GPR:$lhs, GPR:$rhs, bb:$target),
          (BEQ GPR:$lhs, GPR:$rhs, bb:$target)>;
def : Pat<(brcc SETNE, GPR:$lhs, GPR:$rhs, bb:$target),
          (BNE GPR:$lhs, GPR:$rhs, bb:$target)>;
def : Pat<(brcc SETLT, GPR:$lhs, GPR:$rhs, bb:$target),
          (BLT GPR:$lhs, GPR:$rhs, bb:$target)>;
def : Pat<(brcc SETGE, GPR:$lhs, GPR:$rhs, bb:$target),
          (BGE GPR:$lhs, GPR:$rhs, bb:$target)>;
def : Pat<(brcc SETGT, GPR:$lhs, GPR:$rhs, bb:$target),
          (BLT GPR:$rhs, GPR:$lhs, bb:$target)>;
def : Pat<(brcc SETLE, GPR:$lhs, GPR:$rhs, bb:$target),
          (BGE GPR:$rhs, GPR:$lhs, bb:$target)>;
def : Pat<(brcc SETULT, GPR:$lhs, GPR:$rhs, bb:$target),
          (BLTU GPR:$lhs, GPR:$rhs, bb:$target)>;
def : Pat<(brcc SETUGE, GPR:$lhs, GPR:$rhs, bb:$target),
          (BGEU GPR:$lhs, GPR:$rhs, bb:$target)>;
def : Pat<(brcc SETUGT, GPR:$lhs, GPR:$rhs, bb:$target),
          (BLTU GPR:$rhs, GPR:$lhs, bb:$target)>;
def : Pat<(brcc SETULE, GPR:$lhs, GPR:$rhs, bb:$target),
          (BGEU GPR:$rhs, GPR:$lhs, bb:$target)>;

let isBranch = 1, isTerminator = 1, isBarrier = 1 in {
  def JAL : RD32IUpper<7, JumpTarget, "jal">;
  def JALR : RD32IImmALU<8, 0, "jalr"> {
    let isIndirectBranch = 1;
  }

  def PseudoBR : RD32IInst<(outs), (ins JumpTarget:$target), ""> {
    let isCodeGenOnly = 1;
    let isPseudo = 1;
    let Pattern = [(br bb:$target)];
  }
}

def PseudoRET : RD32IInst<(outs), (ins), ""> {
  let isCodeGenOnly = 1;
  let isPseudo = 1;
  let isReturn = 1;
  let isTerminator = 1;
  let isBarrier = 1;
  let Uses = [R1];
  let Pattern = [(rd32i_ret_glue)];
}

let isCodeGenOnly = 1, isPseudo = 1, isCall = 1, Defs = [R1], Uses = [R2] in {
  def PseudoCALL : RD32IInst<(outs), (ins i32imm:$target), "">;
  def PseudoCALLReg : RD32IInst<(outs), (ins GPR:$target), "">;
}

def : Pat<(rd32i_call tglobaladdr:$target), (PseudoCALL tglobaladdr:$target)>;
def : Pat<(rd32i_call texternalsym:$target), (PseudoCALL texternalsym:$target)>;
def : Pat<(rd32i_call GPR:$target), (PseudoCALLReg GPR:$target)>;

let isCodeGenOnly = 1, isPseudo = 1, Size = 0, Defs = [R2], Uses = [R2] in {
  def ADJCALLSTACKDOWN : RD32IInst<(outs), (ins i32imm:$amt1, i32imm:$amt2), ""> {
    let Pattern = [(rd32i_callseq_start timm:$amt1, timm:$amt2)];
  }

  def ADJCALLSTACKUP : RD32IInst<(outs), (ins i32imm:$amt1, i32imm:$amt2), ""> {
    let Pattern = [(rd32i_callseq_end timm:$amt1, timm:$amt2)];
  }
}

class RD32ICSR<bits<3> op, dag outs, dag ins, string asmstr>
    : RD32IEncoding<9, outs, ins, asmstr> {
  let Inst{14-12} = op;
  let hasSideEffects = 1;
}

def CSRR : RD32ICSR<0, (outs GPR:$rd), (ins CSRRead:$csr),
                    "csrr\t$rd, $csr"> {
  bits<5> rd;
  bits<3> csr;
  let Inst{31-23} = 0;
  let Inst{22-20} = csr;
  let Inst{19-15} = 0;
  let Inst{11-7} = rd;
}

def CSRW : RD32ICSR<1, (outs), (ins CSRWrite:$csr, GPR:$rs1),
                    "csrw\t$csr, $rs1"> {
  bits<5> rs1;
  bits<3> csr;
  let Inst{31-23} = 0;
  let Inst{22-20} = csr;
  let Inst{19-15} = rs1;
  let Inst{11-7} = 0;
}

def TRET : RD32ICSR<2, (outs), (ins), "tret"> {
  let Inst{31-15} = 0;
  let Inst{11-7} = 0;
  let isReturn = 1;
  let isTerminator = 1;
  let isBarrier = 1;
}

def LI : RD32IInst<(outs GPR:$rd), (ins LiImm:$imm), "li\t$rd, $imm"> {
  let isPseudo = 1;
}

def AddressAsmOperand : RD32IImmAsmOperand<"Address"> {
  let ParserMethod = "parseImmediate";
}

def Address : Operand<i32> {
  let ParserMatchClass = AddressAsmOperand;
}

def LA : RD32IInst<(outs GPR:$rd), (ins Address:$addr), "la\t$rd, $addr"> {
  let isPseudo = 1;
  let Size = 8;
}

def : InstAlias<"not $rd, $rs1", (XORI GPR:$rd, GPR:$rs1, -1), 0>;
def : InstAlias<"ret", (JALR R0, R1, 0), 0>;
