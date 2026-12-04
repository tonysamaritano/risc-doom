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
#include "RD32ISubtarget.h"
#include "RD32ITargetMachine.h"
#include "llvm/CodeGen/CallingConvLower.h"
#include "llvm/CodeGen/MachineFunction.h"
#include "llvm/CodeGen/SelectionDAG.h"
#include "llvm/IR/Function.h"
#include "llvm/IR/Instructions.h"
#include "llvm/Support/ErrorHandling.h"

using namespace llvm;

#define GET_CALLING_CONV_IMPL
#include "RD32IGenCallingConv.inc"

RD32ITargetLowering::RD32ITargetLowering(const RD32ITargetMachine &TM,
                                         const RD32ISubtarget &STI)
    : TargetLowering(TM, STI) {
  addRegisterClass(MVT::i32, &RD32I::GPRRegClass);
  computeRegisterProperties(STI.getRegisterInfo());
  setOperationAction(ISD::BRCOND, MVT::Other, Expand);
  setBooleanContents(ZeroOrOneBooleanContent);
  setStackPointerRegisterToSaveRestore(RD32I::R2);
  setMinFunctionAlignment(Align(4));
  setPrefFunctionAlignment(Align(4));
}

static bool isRegisterScalar(const Type &Ty) {
  return Ty.isIntegerTy(32) || Ty.isPointerTy();
}

static void checkCallingConvention(CallingConv::ID CallConv, bool IsVarArg,
                                   const Type &ReturnType) {
  if (CallConv != CallingConv::C)
    reportFatalUsageError("RD32I supports only the C calling convention");
  if (IsVarArg)
    reportFatalUsageError("RD32I does not support variadic functions");
  if (!ReturnType.isVoidTy() && !isRegisterScalar(ReturnType))
    reportFatalUsageError("RD32I supports only i32, pointer, and void returns");
}

static void checkArgumentFlags(const ISD::ArgFlagsTy &Flags) {
  if (Flags.isSRet() || Flags.isByVal() || Flags.isByRef() ||
      Flags.isInAlloca() || Flags.isPreallocated() || Flags.isNest() ||
      Flags.isSwiftSelf() || Flags.isSwiftAsync() || Flags.isSwiftError())
    reportFatalUsageError("RD32I does not support special argument passing");
}

SDValue RD32ITargetLowering::LowerFormalArguments(
    SDValue Chain, CallingConv::ID CallConv, bool IsVarArg,
    const SmallVectorImpl<ISD::InputArg> &Ins, const SDLoc &DL,
    SelectionDAG &DAG, SmallVectorImpl<SDValue> &InVals) const {
  MachineFunction &MF = DAG.getMachineFunction();
  const Function &F = MF.getFunction();
  checkCallingConvention(CallConv, IsVarArg, *F.getReturnType());

  for (const Argument &Arg : F.args())
    if (!isRegisterScalar(*Arg.getType()))
      reportFatalUsageError("RD32I supports only i32 and pointer arguments");

  for (const ISD::InputArg &Arg : Ins)
    checkArgumentFlags(Arg.Flags);

  SmallVector<CCValAssign, 8> ArgLocs;
  CCState CCInfo(CallConv, IsVarArg, MF, ArgLocs, *DAG.getContext());
  CCInfo.AnalyzeFormalArguments(Ins, CC_RD32I);
  if (CCInfo.getStackSize() != 0)
    reportFatalUsageError("RD32I does not support stack arguments");

  for (const CCValAssign &ArgLoc : ArgLocs) {
    Register Reg = MF.addLiveIn(ArgLoc.getLocReg(), &RD32I::GPRRegClass);
    InVals.push_back(DAG.getCopyFromReg(Chain, DL, Reg, ArgLoc.getLocVT()));
  }
  return Chain;
}

SDValue
RD32ITargetLowering::LowerReturn(SDValue Chain, CallingConv::ID CallConv,
                                 bool IsVarArg,
                                 const SmallVectorImpl<ISD::OutputArg> &Outs,
                                 const SmallVectorImpl<SDValue> &OutVals,
                                 const SDLoc &DL, SelectionDAG &DAG) const {
  SmallVector<CCValAssign, 1> RetLocs;
  CCState CCInfo(CallConv, IsVarArg, DAG.getMachineFunction(), RetLocs,
                 *DAG.getContext());
  CCInfo.AnalyzeReturn(Outs, RetCC_RD32I);

  if (RetLocs.empty())
    return DAG.getNode(RD32IISD::RET_GLUE, DL, MVT::Other, Chain);

  const CCValAssign &RetLoc = RetLocs.front();
  SDValue Copy = DAG.getCopyToReg(Chain, DL, RetLoc.getLocReg(),
                                  OutVals.front(), SDValue());
  SDValue RetReg = DAG.getRegister(RetLoc.getLocReg(), RetLoc.getLocVT());
  return DAG.getNode(RD32IISD::RET_GLUE, DL, MVT::Other, Copy, RetReg,
                     Copy.getValue(1));
}

SDValue RD32ITargetLowering::LowerCall(CallLoweringInfo &CLI,
                                       SmallVectorImpl<SDValue> &InVals) const {
  checkCallingConvention(CLI.CallConv, CLI.IsVarArg, *CLI.OrigRetTy);
  if (CLI.CB && CLI.CB->isMustTailCall())
    reportFatalUsageError("RD32I does not support musttail calls");
  if (isa_and_nonnull<InvokeInst>(CLI.CB))
    reportFatalUsageError("RD32I does not support exception-handling calls");
  CLI.IsTailCall = false;

  const auto *Callee = dyn_cast<GlobalAddressSDNode>(CLI.Callee);
  if (!Callee || Callee->getOffset() != 0 ||
      !isa<Function>(Callee->getGlobal()))
    reportFatalUsageError("RD32I supports only direct function calls");

  for (const ArgListEntry &Arg : CLI.Args)
    if (!isRegisterScalar(*Arg.OrigTy))
      reportFatalUsageError("RD32I supports only i32 and pointer arguments");

  for (const ISD::OutputArg &Arg : CLI.Outs)
    checkArgumentFlags(Arg.Flags);

  SelectionDAG &DAG = CLI.DAG;
  const SDLoc &DL = CLI.DL;
  MachineFunction &MF = DAG.getMachineFunction();
  SmallVector<CCValAssign, 8> ArgLocs;
  CCState ArgCC(CLI.CallConv, CLI.IsVarArg, MF, ArgLocs, *DAG.getContext());
  ArgCC.AnalyzeCallOperands(CLI.Outs, CC_RD32I);
  if (ArgCC.getStackSize() != 0)
    reportFatalUsageError("RD32I does not support stack arguments");

  SDValue Target =
      DAG.getTargetGlobalAddress(Callee->getGlobal(), DL, MVT::i32);
  SDValue Chain = DAG.getCALLSEQ_START(CLI.Chain, 0, 0, DL);
  SmallVector<SDValue, 12> CallOps = {Chain, Target};
  const TargetRegisterInfo *RegInfo = MF.getSubtarget().getRegisterInfo();
  const uint32_t *Mask = RegInfo->getCallPreservedMask(MF, CLI.CallConv);
  CallOps.push_back(DAG.getRegisterMask(Mask));

  // Keep the argument copies with the call and record their physical uses.
  SDValue Glue;
  for (const CCValAssign &ArgLoc : ArgLocs) {
    MCRegister Reg = ArgLoc.getLocReg();
    SDValue ArgValue = CLI.OutVals[ArgLoc.getValNo()];
    Chain = DAG.getCopyToReg(Chain, DL, Reg, ArgValue, Glue);
    Glue = Chain.getValue(1);
    CallOps.push_back(DAG.getRegister(Reg, ArgLoc.getLocVT()));
  }
  CallOps[0] = Chain;
  if (Glue)
    CallOps.push_back(Glue);

  SDValue Call = DAG.getNode(RD32IISD::CALL, DL,
                             DAG.getVTList(MVT::Other, MVT::Glue), CallOps);
  Chain = DAG.getCALLSEQ_END(Call, 0, 0, Call.getValue(1), DL);

  SmallVector<CCValAssign, 1> RetLocs;
  CCState RetCC(CLI.CallConv, CLI.IsVarArg, MF, RetLocs, *DAG.getContext());
  RetCC.AnalyzeCallResult(CLI.Ins, RetCC_RD32I);
  if (RetLocs.empty())
    return Chain;

  const CCValAssign &RetLoc = RetLocs.front();
  SDValue Result = DAG.getCopyFromReg(Chain, DL, RetLoc.getLocReg(),
                                      RetLoc.getLocVT(), Chain.getValue(1));
  InVals.push_back(Result);
  return Result.getValue(1);
}
