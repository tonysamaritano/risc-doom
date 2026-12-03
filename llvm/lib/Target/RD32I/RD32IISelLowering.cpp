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
#include "llvm/Support/ErrorHandling.h"

using namespace llvm;

#define GET_CALLING_CONV_IMPL
#include "RD32IGenCallingConv.inc"

RD32ITargetLowering::RD32ITargetLowering(const RD32ITargetMachine &TM,
                                         const RD32ISubtarget &STI)
    : TargetLowering(TM, STI) {
  addRegisterClass(MVT::i32, &RD32I::GPRRegClass);
  computeRegisterProperties(STI.getRegisterInfo());
  setStackPointerRegisterToSaveRestore(RD32I::R2);
  setMinFunctionAlignment(Align(4));
  setPrefFunctionAlignment(Align(4));
}

static bool isRegisterScalar(const Type &Ty) {
  return Ty.isIntegerTy(32) || Ty.isPointerTy();
}

SDValue RD32ITargetLowering::LowerFormalArguments(
    SDValue Chain, CallingConv::ID CallConv, bool IsVarArg,
    const SmallVectorImpl<ISD::InputArg> &Ins, const SDLoc &DL,
    SelectionDAG &DAG, SmallVectorImpl<SDValue> &InVals) const {
  if (CallConv != CallingConv::C)
    reportFatalUsageError("RD32I supports only the C calling convention");
  if (IsVarArg)
    reportFatalUsageError("RD32I does not support variadic functions");

  MachineFunction &MF = DAG.getMachineFunction();
  const Function &F = MF.getFunction();
  if (!F.getReturnType()->isVoidTy() && !isRegisterScalar(*F.getReturnType()))
    reportFatalUsageError("RD32I supports only i32, pointer, and void returns");

  for (const Argument &Arg : F.args())
    if (!isRegisterScalar(*Arg.getType()))
      reportFatalUsageError("RD32I supports only i32 and pointer arguments");

  for (const ISD::InputArg &Arg : Ins) {
    const ISD::ArgFlagsTy &Flags = Arg.Flags;
    if (Flags.isSRet() || Flags.isByVal() || Flags.isByRef() ||
        Flags.isInAlloca() || Flags.isPreallocated() || Flags.isNest() ||
        Flags.isSwiftSelf() || Flags.isSwiftAsync() || Flags.isSwiftError())
      reportFatalUsageError("RD32I does not support special argument passing");
  }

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
  reportFatalUsageError("RD32I does not support function calls");
}
