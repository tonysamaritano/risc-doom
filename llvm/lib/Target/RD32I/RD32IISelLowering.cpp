//===-- RD32IISelLowering.cpp - RISC-DOOM DAG lowering
//---------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "RD32IISelLowering.h"
#include "MCTargetDesc/RD32IMCTargetDesc.h"
#include "RD32IMachineFunctionInfo.h"
#include "RD32ISubtarget.h"
#include "RD32ITargetMachine.h"
#include "llvm/ADT/APInt.h"
#include "llvm/ADT/STLExtras.h"
#include "llvm/CodeGen/CallingConvLower.h"
#include "llvm/CodeGen/MachineFrameInfo.h"
#include "llvm/CodeGen/MachineFunction.h"
#include "llvm/CodeGen/SelectionDAG.h"
#include "llvm/IR/Function.h"
#include "llvm/IR/InstIterator.h"
#include "llvm/IR/Instructions.h"
#include "llvm/IR/IntrinsicsRD32I.h"
#include "llvm/Support/ErrorHandling.h"
#include <utility>

using namespace llvm;

#define GET_CALLING_CONV_IMPL
#include "RD32IGenCallingConv.inc"

RD32ITargetLowering::RD32ITargetLowering(const RD32ITargetMachine &TM,
                                         const RD32ISubtarget &STI)
    : TargetLowering(TM, STI) {
  addRegisterClass(MVT::i32, &RD32I::GPRRegClass);
  computeRegisterProperties(STI.getRegisterInfo());
  for (auto Ext : {ISD::EXTLOAD, ISD::ZEXTLOAD, ISD::SEXTLOAD})
    setLoadExtAction(Ext, MVT::i32, MVT::i1, Promote);
  setOperationAction(ISD::BRCOND, MVT::Other, Expand);
  setOperationAction(ISD::VASTART, MVT::Other, Custom);
  setOperationAction(ISD::VAARG, MVT::Other, Custom);
  setOperationAction({ISD::VACOPY, ISD::VAEND}, MVT::Other, Expand);
  setMinStackArgumentAlignment(Align(4));
  setOperationAction(ISD::SELECT_CC, MVT::i32, Expand);
  setOperationAction(ISD::SELECT, MVT::i32, Custom);
  if (STI.hasDFix())
    setTargetDAGCombine(ISD::TRUNCATE);
  if (STI.hasM()) {
    setOperationAction(ISD::MUL, MVT::i64, Custom);
  } else {
    setOperationAction({ISD::MUL, ISD::UDIV, ISD::SDIV, ISD::UREM, ISD::SREM},
                       MVT::i32, LibCall);
    setOperationAction({ISD::MULHU, ISD::MULHS}, MVT::i32, Expand);
  }
  setOperationAction({ISD::SMUL_LOHI, ISD::UMUL_LOHI, ISD::SDIVREM,
                      ISD::UDIVREM, ISD::CTPOP, ISD::CTLZ, ISD::CTTZ,
                      ISD::ROTL, ISD::ROTR, ISD::BSWAP, ISD::SMIN, ISD::SMAX,
                      ISD::UMIN, ISD::UMAX, ISD::ABS}, MVT::i32, Expand);
  for (MVT VT : {MVT::i1, MVT::i8, MVT::i16})
    setOperationAction(ISD::SIGN_EXTEND_INREG, VT, Expand);
  setOperationAction({ISD::SHL_PARTS, ISD::SRL_PARTS, ISD::SRA_PARTS},
                     MVT::i32, Custom);
  setMinimumJumpTableEntries(UINT_MAX);
  setBooleanContents(ZeroOrOneBooleanContent);
  setStackPointerRegisterToSaveRestore(RD32I::R2);
  setMinFunctionAlignment(Align(4));
  setPrefFunctionAlignment(Align(4));
}

SDValue RD32ITargetLowering::PerformDAGCombine(SDNode *N,
                                              DAGCombinerInfo &DCI) const {
  if (N->getOpcode() != ISD::TRUNCATE || N->getValueType(0) != MVT::i32 ||
      !DCI.isBeforeLegalize())
    return SDValue();

  SDValue Shifted = N->getOperand(0);
  if (Shifted.getValueType() != MVT::i64 ||
      (Shifted.getOpcode() != ISD::SRA && Shifted.getOpcode() != ISD::SRL))
    return SDValue();

  SDValue Product = Shifted.getOperand(0);
  auto *ShiftAmount = dyn_cast<ConstantSDNode>(Shifted.getOperand(1));
  if (Product.getOpcode() != ISD::MUL || !ShiftAmount ||
      ShiftAmount->getZExtValue() != 16)
    return SDValue();

  SDValue LHS = Product.getOperand(0);
  SDValue RHS = Product.getOperand(1);
  SelectionDAG &DAG = DCI.DAG;
  if (DAG.ComputeMaxSignificantBits(LHS) > 32 ||
      DAG.ComputeMaxSignificantBits(RHS) > 32)
    return SDValue();

  // Both operands fit in signed 32 bits. Shifting either way leaves the
  // product's bits 47:16 in the low result word.
  SDLoc DL(N);
  return DAG.getNode(ISD::INTRINSIC_WO_CHAIN, DL, MVT::i32,
                     DAG.getConstant(Intrinsic::rd32i_d_fixmul, DL, MVT::i32),
                     DAG.getNode(ISD::TRUNCATE, DL, MVT::i32, LHS),
                     DAG.getNode(ISD::TRUNCATE, DL, MVT::i32, RHS));
}

void RD32ITargetLowering::ReplaceNodeResults(
    SDNode *N, SmallVectorImpl<SDValue> &Results, SelectionDAG &DAG) const {
  assert(N->getOpcode() == ISD::MUL && N->getValueType(0) == MVT::i64 &&
         "Unexpected custom legalization");
  SDValue LHS = N->getOperand(0);
  SDValue RHS = N->getOperand(1);
  APInt HighMask = APInt::getHighBitsSet(64, 32);
  bool LHSUnsigned = DAG.MaskedValueIsZero(LHS, HighMask);
  bool RHSUnsigned = DAG.MaskedValueIsZero(RHS, HighMask);
  bool LHSSigned = DAG.ComputeMaxSignificantBits(LHS) <= 32;
  bool RHSSigned = DAG.ComputeMaxSignificantBits(RHS) <= 32;

  unsigned HighOpcode;
  if (LHSUnsigned && RHSUnsigned) {
    HighOpcode = ISD::MULHU;
  } else if (LHSSigned && RHSSigned) {
    HighOpcode = ISD::MULHS;
  } else if (LHSSigned && RHSUnsigned) {
    HighOpcode = RD32IISD::MULHSU;
  } else if (LHSUnsigned && RHSSigned) {
    HighOpcode = RD32IISD::MULHSU;
    std::swap(LHS, RHS);
  } else {
    // Use the generic expansion for full-width operands.
    return;
  }

  SDLoc DL(N);
  LHS = DAG.getNode(ISD::TRUNCATE, DL, MVT::i32, LHS);
  RHS = DAG.getNode(ISD::TRUNCATE, DL, MVT::i32, RHS);
  SDValue Lo = DAG.getNode(ISD::MUL, DL, MVT::i32, LHS, RHS);
  SDValue Hi = DAG.getNode(HighOpcode, DL, MVT::i32, LHS, RHS);
  Results.push_back(DAG.getNode(ISD::BUILD_PAIR, DL, MVT::i64, Lo, Hi));
}

static bool isVariadicScalar(const Type &Ty) {
  return Ty.isIntegerTy(32) || Ty.isIntegerTy(64) || Ty.isPointerTy() ||
         Ty.isFloatTy() || Ty.isDoubleTy();
}

static bool isABIScalar(const Type &Ty) {
  return isVariadicScalar(Ty) || Ty.isIntegerTy(1) || Ty.isIntegerTy(8) ||
         Ty.isIntegerTy(16);
}

static void checkCallingConvention(CallingConv::ID CallConv,
                                   const Type &ReturnType) {
  if (CallConv != CallingConv::C && CallConv != CallingConv::Fast)
    reportFatalUsageError(
        "RD32I supports only the C and fast calling conventions");
  if (!ReturnType.isVoidTy() && !isABIScalar(ReturnType))
    reportFatalUsageError(
        "RD32I supports only integer, pointer, float, double, and void returns");
}

static void checkArgumentFlags(const ISD::ArgFlagsTy &Flags) {
  if (Flags.isByRef() || Flags.isInAlloca() || Flags.isPreallocated() ||
      Flags.isNest() || Flags.isSwiftSelf() || Flags.isSwiftAsync() ||
      Flags.isSwiftError())
    reportFatalUsageError("RD32I does not support special argument passing");
}

SDValue RD32ITargetLowering::LowerFormalArguments(
    SDValue Chain, CallingConv::ID CallConv, bool IsVarArg,
    const SmallVectorImpl<ISD::InputArg> &Ins, const SDLoc &DL,
    SelectionDAG &DAG, SmallVectorImpl<SDValue> &InVals) const {
  MachineFunction &MF = DAG.getMachineFunction();
  const Function &F = MF.getFunction();
  checkCallingConvention(CallConv, *F.getReturnType());

  for (const Argument &Arg : F.args())
    if (!isABIScalar(*Arg.getType()))
      reportFatalUsageError(
          "RD32I supports only integer, pointer, float, and double arguments");

  // Validate va_arg before DAG type legalization can split or promote it.
  for (const Instruction &I : instructions(F))
    if (isa<VAArgInst>(I) && !isVariadicScalar(*I.getType()))
      reportFatalUsageError(
          "RD32I supports only i32, i64, pointer, float, and double va_arg types");

  for (const ISD::InputArg &Arg : Ins)
    checkArgumentFlags(Arg.Flags);

  SmallVector<CCValAssign, 8> ArgLocs;
  CCState CCInfo(CallConv, IsVarArg, MF, ArgLocs, *DAG.getContext());
  CCInfo.AnalyzeFormalArguments(Ins, CC_RD32I);

  MachineFrameInfo &MFI = MF.getFrameInfo();
  for (const CCValAssign &ArgLoc : ArgLocs) {
    if (ArgLoc.isRegLoc()) {
      Register Reg = MF.addLiveIn(ArgLoc.getLocReg(), &RD32I::GPRRegClass);
      InVals.push_back(DAG.getCopyFromReg(Chain, DL, Reg, ArgLoc.getLocVT()));
    } else {
      int FI = MFI.CreateFixedObject(4, ArgLoc.getLocMemOffset(),
                                     /*IsImmutable=*/true);
      SDValue Address = DAG.getFrameIndex(FI, MVT::i32);
      InVals.push_back(DAG.getLoad(ArgLoc.getLocVT(), DL, Chain, Address,
                                   MachinePointerInfo::getFixedStack(MF, FI)));
    }
  }

  if (!IsVarArg)
    return Chain;

  static constexpr MCPhysReg ArgRegs[] = {RD32I::R3, RD32I::R4, RD32I::R5,
                                          RD32I::R6, RD32I::R7, RD32I::R8,
                                          RD32I::R9, RD32I::R10};
  unsigned FirstReg = CCInfo.getFirstUnallocated(ArgRegs);
  int SaveSize = 4 * static_cast<int>(std::size(ArgRegs) - FirstReg);

  // Save the remaining argument registers directly below the incoming stack
  // arguments so va_list can walk both areas with one pointer. A negative
  // fixed object reserves this span ahead of locals and callee-saved spills.
  int FI = SaveSize ? MFI.CreateFixedObject(SaveSize, -SaveSize,
                                            /*IsImmutable=*/false)
                    : MFI.CreateFixedObject(4, CCInfo.getStackSize(),
                                            /*IsImmutable=*/true);
  MF.getInfo<RD32IMachineFunctionInfo>()->VarArgsFrameIndex = FI;
  if (SaveSize == 0)
    return Chain;

  SDValue Base = DAG.getFrameIndex(FI, MVT::i32);
  SmallVector<SDValue, 8> Stores;
  for (unsigned I = FirstReg; I != std::size(ArgRegs); ++I) {
    Register Reg = MF.addLiveIn(ArgRegs[I], &RD32I::GPRRegClass);
    SDValue Value = DAG.getCopyFromReg(Chain, DL, Reg, MVT::i32);
    unsigned Offset = 4 * (I - FirstReg);
    SDValue Address =
        DAG.getMemBasePlusOffset(Base, TypeSize::getFixed(Offset), DL);
    Stores.push_back(
        DAG.getStore(Chain, DL, Value, Address,
                     MachinePointerInfo::getFixedStack(MF, FI, Offset)));
  }
  return DAG.getNode(ISD::TokenFactor, DL, MVT::Other, Stores);
}

SDValue RD32ITargetLowering::LowerOperation(SDValue Op,
                                            SelectionDAG &DAG) const {
  if (Op.getOpcode() == ISD::SHL_PARTS || Op.getOpcode() == ISD::SRL_PARTS ||
      Op.getOpcode() == ISD::SRA_PARTS) {
    SDValue Lo, Hi;
    expandShiftParts(Op.getNode(), Lo, Hi, DAG);
    return DAG.getMergeValues({Lo, Hi}, SDLoc(Op));
  }
  if (Op.getOpcode() == ISD::SELECT) {
    // Turn a boolean into a word mask and select the differing bits.
    SDLoc DL(Op);
    SDValue Cond = DAG.getZExtOrTrunc(Op.getOperand(0), DL, MVT::i32);
    SDValue Mask = DAG.getNegative(Cond, DL, MVT::i32);
    SDValue Diff = DAG.getNode(ISD::XOR, DL, MVT::i32, Op.getOperand(1),
                               Op.getOperand(2));
    return DAG.getNode(ISD::XOR, DL, MVT::i32, Op.getOperand(2),
                       DAG.getNode(ISD::AND, DL, MVT::i32, Mask, Diff));
  }
  if (Op.getOpcode() == ISD::VAARG) {
    // Type legalization splits double into two words. The variadic cursor
    // stays word-aligned even when double has greater alignment in memory.
    assert(Op.getValueType() == MVT::i32);
    SDValue Word = DAG.getVAArg(MVT::i32, SDLoc(Op), Op.getOperand(0),
                                Op.getOperand(1), Op.getOperand(2), 4);
    return DAG.expandVAArg(Word.getNode());
  }
  assert(Op.getOpcode() == ISD::VASTART && "Unexpected custom lowering");
  const auto &MF = DAG.getMachineFunction();
  int FI = MF.getInfo<RD32IMachineFunctionInfo>()->VarArgsFrameIndex;
  SDValue Address = DAG.getFrameIndex(FI, MVT::i32);
  const Value *List = cast<SrcValueSDNode>(Op.getOperand(2))->getValue();
  return DAG.getStore(Op.getOperand(0), SDLoc(Op), Address, Op.getOperand(1),
                      MachinePointerInfo(List));
}

SDValue
RD32ITargetLowering::LowerReturn(SDValue Chain, CallingConv::ID CallConv,
                                 bool IsVarArg,
                                 const SmallVectorImpl<ISD::OutputArg> &Outs,
                                 const SmallVectorImpl<SDValue> &OutVals,
                                 const SDLoc &DL, SelectionDAG &DAG) const {
  SmallVector<CCValAssign, 2> RetLocs;
  CCState CCInfo(CallConv, IsVarArg, DAG.getMachineFunction(), RetLocs,
                 *DAG.getContext());
  CCInfo.AnalyzeReturn(Outs, RetCC_RD32I);

  SmallVector<SDValue, 4> RetOps = {Chain};
  SDValue Glue;
  for (const CCValAssign &Loc : RetLocs) {
    MCRegister Reg = Loc.getLocReg();
    Chain = DAG.getCopyToReg(Chain, DL, Reg, OutVals[Loc.getValNo()], Glue);
    Glue = Chain.getValue(1);
    RetOps.push_back(DAG.getRegister(Reg, Loc.getLocVT()));
  }
  RetOps[0] = Chain;
  if (Glue)
    RetOps.push_back(Glue);
  return DAG.getNode(RD32IISD::RET_GLUE, DL, MVT::Other, RetOps);
}

SDValue RD32ITargetLowering::LowerCall(CallLoweringInfo &CLI,
                                       SmallVectorImpl<SDValue> &InVals) const {
  checkCallingConvention(CLI.CallConv, *CLI.OrigRetTy);
  if (CLI.CB && CLI.CB->isMustTailCall())
    reportFatalUsageError("RD32I does not support musttail calls");
  if (isa_and_nonnull<InvokeInst>(CLI.CB))
    reportFatalUsageError("RD32I does not support exception-handling calls");
  CLI.IsTailCall = false;

  for (const auto &[Index, Arg] : enumerate(CLI.Args)) {
    bool IsVariadic = CLI.IsVarArg && Index >= CLI.NumFixedArgs;
    if (IsVariadic && !isVariadicScalar(*Arg.OrigTy))
      reportFatalUsageError(
          "RD32I supports only i32, i64, pointer, float, and double variadic arguments");
    if (!isABIScalar(*Arg.OrigTy))
      reportFatalUsageError(
          "RD32I supports only integer, pointer, float, and double arguments");
  }

  for (const ISD::OutputArg &Arg : CLI.Outs)
    checkArgumentFlags(Arg.Flags);

  SelectionDAG &DAG = CLI.DAG;
  const SDLoc &DL = CLI.DL;
  MachineFunction &MF = DAG.getMachineFunction();
  SmallVector<CCValAssign, 8> ArgLocs;
  CCState ArgCC(CLI.CallConv, CLI.IsVarArg, MF, ArgLocs, *DAG.getContext());
  ArgCC.AnalyzeCallOperands(CLI.Outs, CC_RD32I);

  // Like sret, a byval parameter passes a pointer in an ordinary argument
  // slot. Give the callee a private copy of the byval object in our frame.
  SDValue Chain = CLI.Chain;
  auto ArgValues = CLI.OutVals;
  MachineFrameInfo &MFI = MF.getFrameInfo();
  Align StackAlign = MF.getSubtarget().getFrameLowering()->getStackAlign();
  for (const auto &[Index, Arg] : enumerate(CLI.Outs)) {
    if (!Arg.Flags.isByVal())
      continue;
    unsigned Size = Arg.Flags.getByValSize();
    Align Alignment = Arg.Flags.getNonZeroByValAlign();
    if (Alignment > StackAlign)
      reportFatalUsageError(
          "RD32I does not support over-aligned byval arguments");
    int FI = MFI.CreateStackObject(std::max(1u, Size), Alignment,
                                   /*isSpillSlot=*/false);
    SDValue Copy = DAG.getFrameIndex(FI, MVT::i32);
    Chain = DAG.getMemcpy(Chain, DL, Copy, ArgValues[Index],
                          DAG.getConstant(Size, DL, MVT::i32), Alignment,
                          Alignment, /*IsVolatile=*/false,
                          /*AlwaysInline=*/true, /*CI=*/nullptr,
                          /*OverrideTailCall=*/false,
                          MachinePointerInfo::getFixedStack(MF, FI),
                          MachinePointerInfo());
    ArgValues[Index] = Copy;
  }

  uint64_t StackBytes = ArgCC.getStackSize();
  SDValue Target = CLI.Callee;
  if (const auto *Callee = dyn_cast<GlobalAddressSDNode>(Target)) {
    const GlobalValue *Symbol = Callee->getGlobal();
    if (Callee->getOffset() != 0 || !Symbol->getValueType()->isFunctionTy())
      reportFatalUsageError("RD32I direct calls require a function symbol");
    Target = DAG.getTargetGlobalAddress(Symbol, DL, MVT::i32);
  } else if (const auto *Callee = dyn_cast<ExternalSymbolSDNode>(Target)) {
    Target = DAG.getTargetExternalSymbol(Callee->getSymbol(), MVT::i32);
  }
  Chain = DAG.getCALLSEQ_START(Chain, StackBytes, 0, DL);

  if (StackBytes != 0) {
    SDValue Stack = DAG.getCopyFromReg(Chain, DL, RD32I::R2, MVT::i32);
    SmallVector<SDValue, 8> Stores;
    for (const CCValAssign &ArgLoc : ArgLocs) {
      if (!ArgLoc.isMemLoc())
        continue;
      int64_t Offset = ArgLoc.getLocMemOffset();
      SDValue Address = DAG.getNode(ISD::ADD, DL, MVT::i32, Stack,
                                    DAG.getIntPtrConstant(Offset, DL));
      Stores.push_back(DAG.getStore(Chain, DL, ArgValues[ArgLoc.getValNo()],
                                    Address,
                                    MachinePointerInfo::getStack(MF, Offset)));
    }
    Chain = DAG.getNode(ISD::TokenFactor, DL, MVT::Other, Stores);
  }

  SmallVector<SDValue, 12> CallOps = {Chain, Target};
  const TargetRegisterInfo *RegInfo = MF.getSubtarget().getRegisterInfo();
  const uint32_t *Mask = RegInfo->getCallPreservedMask(MF, CLI.CallConv);
  CallOps.push_back(DAG.getRegisterMask(Mask));

  // Keep the argument copies with the call and record their physical uses.
  SDValue Glue;
  for (const CCValAssign &ArgLoc : ArgLocs) {
    if (!ArgLoc.isRegLoc())
      continue;
    MCRegister Reg = ArgLoc.getLocReg();
    SDValue ArgValue = ArgValues[ArgLoc.getValNo()];
    Chain = DAG.getCopyToReg(Chain, DL, Reg, ArgValue, Glue);
    Glue = Chain.getValue(1);
    CallOps.push_back(DAG.getRegister(Reg, ArgLoc.getLocVT()));
  }
  CallOps[0] = Chain;
  if (Glue)
    CallOps.push_back(Glue);

  SDValue Call = DAG.getNode(RD32IISD::CALL, DL,
                             DAG.getVTList(MVT::Other, MVT::Glue), CallOps);
  Chain = DAG.getCALLSEQ_END(Call, StackBytes, 0, Call.getValue(1), DL);

  SmallVector<CCValAssign, 2> RetLocs;
  CCState RetCC(CLI.CallConv, CLI.IsVarArg, MF, RetLocs, *DAG.getContext());
  RetCC.AnalyzeCallResult(CLI.Ins, RetCC_RD32I);
  Glue = Chain.getValue(1);
  for (const CCValAssign &Loc : RetLocs) {
    SDValue Result = DAG.getCopyFromReg(Chain, DL, Loc.getLocReg(),
                                       Loc.getLocVT(), Glue);
    InVals.push_back(Result);
    Chain = Result.getValue(1);
    Glue = Result.getValue(2);
  }
  return Chain;
}
