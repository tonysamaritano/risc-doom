//===-- RD32IISelLowering.h - RISC-DOOM DAG lowering ------------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIB_TARGET_RD32I_RD32IISELLOWERING_H
#define LLVM_LIB_TARGET_RD32I_RD32IISELLOWERING_H

#include "llvm/CodeGen/TargetLowering.h"

namespace llvm {

class RD32ISubtarget;
class RD32ITargetMachine;

namespace RD32IISD {
enum NodeType : unsigned {
  FIRST_NUMBER = ISD::BUILTIN_OP_END,
  RET_GLUE,
  CALL,
  MULHSU,
};
} // namespace RD32IISD

class RD32ITargetLowering : public TargetLowering {
public:
  explicit RD32ITargetLowering(const RD32ITargetMachine &TM,
                               const RD32ISubtarget &STI);

  // The Booth multiplier blocks issue. Prefer SelectionDAG's short
  // shift/add sequences when the word-sized constant admits one.
  bool decomposeMulByConstant(LLVMContext &, EVT VT, SDValue) const override {
    return VT == MVT::i32;
  }

  SDValue LowerOperation(SDValue Op, SelectionDAG &DAG) const override;

  SDValue PerformDAGCombine(SDNode *N, DAGCombinerInfo &DCI) const override;

  void ReplaceNodeResults(SDNode *N, SmallVectorImpl<SDValue> &Results,
                          SelectionDAG &DAG) const override;

  SDValue LowerFormalArguments(SDValue Chain, CallingConv::ID CallConv,
                               bool IsVarArg,
                               const SmallVectorImpl<ISD::InputArg> &Ins,
                               const SDLoc &DL, SelectionDAG &DAG,
                               SmallVectorImpl<SDValue> &InVals) const override;

  SDValue LowerReturn(SDValue Chain, CallingConv::ID CallConv, bool IsVarArg,
                      const SmallVectorImpl<ISD::OutputArg> &Outs,
                      const SmallVectorImpl<SDValue> &OutVals, const SDLoc &DL,
                      SelectionDAG &DAG) const override;

  SDValue LowerCall(CallLoweringInfo &CLI,
                    SmallVectorImpl<SDValue> &InVals) const override;
};

} // namespace llvm

#endif
