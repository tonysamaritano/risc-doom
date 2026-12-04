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
#include "llvm/CodeGen/CallingConvLower.h"
#include "llvm/CodeGen/MachineFrameInfo.h"
#include "llvm/CodeGen/MachineFunction.h"
#include "llvm/CodeGen/SelectionDAG.h"
#include "llvm/IR/Function.h"
#include "llvm/IR/InstIterator.h"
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
  setOperationAction(ISD::VASTART, MVT::Other, Custom);
  setOperationAction({ISD::VAARG, ISD::VACOPY, ISD::VAEND}, MVT::Other, Expand);
  setMinStackArgumentAlignment(Align(4));
  setBooleanContents(ZeroOrOneBooleanContent);
  setStackPointerRegisterToSaveRestore(RD32I::R2);
  setMinFunctionAlignment(Align(4));
  setPrefFunctionAlignment(Align(4));
}

static bool isWordScalar(const Type &Ty) {
  return Ty.isIntegerTy(32) || Ty.isPointerTy();
}

static void checkCallingConvention(CallingConv::ID CallConv,
                                   const Type &ReturnType) {
  if (CallConv != CallingConv::C)
    reportFatalUsageError("RD32I supports only the C calling convention");
  if (!ReturnType.isVoidTy() && !isWordScalar(ReturnType))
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
  checkCallingConvention(CallConv, *F.getReturnType());

  for (const Argument &Arg : F.args())
    if (!isWordScalar(*Arg.getType()))
      reportFatalUsageError("RD32I supports only i32 and pointer arguments");

  // Validate va_arg before DAG type legalization can split or promote it.
  for (const Instruction &I : instructions(F))
    if (isa<VAArgInst>(I) && !isWordScalar(*I.getType()))
      reportFatalUsageError("RD32I supports only i32 and pointer va_arg types");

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
  checkCallingConvention(CLI.CallConv, *CLI.OrigRetTy);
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
    if (!isWordScalar(*Arg.OrigTy))
      reportFatalUsageError("RD32I supports only i32 and pointer arguments");

  for (const ISD::OutputArg &Arg : CLI.Outs)
    checkArgumentFlags(Arg.Flags);

  SelectionDAG &DAG = CLI.DAG;
  const SDLoc &DL = CLI.DL;
  MachineFunction &MF = DAG.getMachineFunction();
  SmallVector<CCValAssign, 8> ArgLocs;
  CCState ArgCC(CLI.CallConv, CLI.IsVarArg, MF, ArgLocs, *DAG.getContext());
  ArgCC.AnalyzeCallOperands(CLI.Outs, CC_RD32I);

  uint64_t StackBytes = ArgCC.getStackSize();
  SDValue Target =
      DAG.getTargetGlobalAddress(Callee->getGlobal(), DL, MVT::i32);
  SDValue Chain = DAG.getCALLSEQ_START(CLI.Chain, StackBytes, 0, DL);

  if (StackBytes != 0) {
    SDValue Stack = DAG.getCopyFromReg(Chain, DL, RD32I::R2, MVT::i32);
    SmallVector<SDValue, 8> Stores;
    for (const CCValAssign &ArgLoc : ArgLocs) {
      if (!ArgLoc.isMemLoc())
        continue;
      int64_t Offset = ArgLoc.getLocMemOffset();
      SDValue Address = DAG.getNode(ISD::ADD, DL, MVT::i32, Stack,
                                    DAG.getIntPtrConstant(Offset, DL));
      Stores.push_back(DAG.getStore(Chain, DL, CLI.OutVals[ArgLoc.getValNo()],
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
  Chain = DAG.getCALLSEQ_END(Call, StackBytes, 0, Call.getValue(1), DL);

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
