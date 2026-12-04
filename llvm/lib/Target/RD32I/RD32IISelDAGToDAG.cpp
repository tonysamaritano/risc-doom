//===-- RD32IISelDAGToDAG.cpp - RISC-DOOM DAG instruction selector
//---------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "MCTargetDesc/RD32IMCTargetDesc.h"
#include "RD32I.h"
#include "RD32IISelLowering.h"
#include "RD32ITargetMachine.h"
#include "llvm/CodeGen/MachineFunction.h"
#include "llvm/CodeGen/SelectionDAG.h"
#include "llvm/CodeGen/SelectionDAGISel.h"
#include "llvm/Support/MathExtras.h"

using namespace llvm;

#define DEBUG_TYPE "rd32i-isel"

namespace {

class RD32IDAGToDAGISel : public SelectionDAGISel {
  const RD32ISubtarget *Subtarget = nullptr;

public:
  RD32IDAGToDAGISel(RD32ITargetMachine &TM, CodeGenOptLevel OptLevel)
      : SelectionDAGISel(TM, OptLevel) {}

  bool runOnMachineFunction(MachineFunction &MF) override {
    Subtarget = &MF.getSubtarget<RD32ISubtarget>();
    return SelectionDAGISel::runOnMachineFunction(MF);
  }

private:
  void Select(SDNode *Node) override;
  bool selectAddrRegImm(SDValue Addr, SDValue &Base, SDValue &Offset);

#include "RD32IGenDAGISel.inc"
};

void RD32IDAGToDAGISel::Select(SDNode *Node) {
  if (Node->isMachineOpcode()) {
    Node->setNodeId(-1);
    return;
  }

  SDLoc DL(Node);
  if (Node->getOpcode() == ISD::GlobalAddress) {
    auto *Address = cast<GlobalAddressSDNode>(Node);
    SDValue Target = CurDAG->getTargetGlobalAddress(
        Address->getGlobal(), DL, MVT::i32, Address->getOffset());
    CurDAG->SelectNodeTo(Node, RD32I::LA, MVT::i32, Target);
    return;
  }

  if (Node->getOpcode() == ISD::FrameIndex) {
    auto *Frame = cast<FrameIndexSDNode>(Node);
    SDValue Index = CurDAG->getTargetFrameIndex(Frame->getIndex(), MVT::i32);
    SDValue Zero = CurDAG->getTargetConstant(0, DL, MVT::i32);
    CurDAG->SelectNodeTo(Node, RD32I::ADDI, MVT::i32, Index, Zero);
    return;
  }

  if (Node->getOpcode() == ISD::Constant) {
    auto *Const = cast<ConstantSDNode>(Node);
    if (Const->isZero()) {
      SDValue Zero = CurDAG->getCopyFromReg(CurDAG->getEntryNode(), DL,
                                            RD32I::R0, MVT::i32);
      ReplaceNode(Node, Zero.getNode());
      return;
    }

    // LUI supplies the upper bits after accounting for ADDI's signed low bits.
    uint64_t Value = Const->getZExtValue();
    int64_t Low = SignExtend64<12>(Value);
    uint64_t High = ((Value + 0x800) >> 12) & 0xfffff;
    SDValue Base = CurDAG->getRegister(RD32I::R0, MVT::i32);
    if (High != 0) {
      SDValue Imm = CurDAG->getTargetConstant(High, DL, MVT::i32);
      if (Low == 0) {
        CurDAG->SelectNodeTo(Node, RD32I::LUI, MVT::i32, Imm);
        return;
      }
      Base = SDValue(CurDAG->getMachineNode(RD32I::LUI, DL, MVT::i32, Imm), 0);
    }
    SDValue Imm = CurDAG->getSignedTargetConstant(Low, DL, MVT::i32);
    CurDAG->SelectNodeTo(Node, RD32I::ADDI, MVT::i32, Base, Imm);
    return;
  }

  SelectCode(Node);
}

bool RD32IDAGToDAGISel::selectAddrRegImm(SDValue Addr, SDValue &Base,
                                         SDValue &Offset) {
  Base = Addr;
  int64_t Imm = 0;
  if (CurDAG->isBaseWithConstantOffset(Addr)) {
    int64_t Addend = cast<ConstantSDNode>(Addr.getOperand(1))->getSExtValue();
    if (isInt<12>(Addend)) {
      Base = Addr.getOperand(0);
      Imm = Addend;
    }
  }

  if (auto *Frame = dyn_cast<FrameIndexSDNode>(Base))
    Base = CurDAG->getTargetFrameIndex(Frame->getIndex(), MVT::i32);
  Offset = CurDAG->getSignedTargetConstant(Imm, SDLoc(Addr), MVT::i32);
  return true;
}

class RD32IDAGToDAGISelLegacy : public SelectionDAGISelLegacy {
public:
  static char ID;

  RD32IDAGToDAGISelLegacy(RD32ITargetMachine &TM, CodeGenOptLevel OptLevel)
      : SelectionDAGISelLegacy(
            ID, std::make_unique<RD32IDAGToDAGISel>(TM, OptLevel)) {}
};

} // namespace

char RD32IDAGToDAGISelLegacy::ID = 0;

INITIALIZE_PASS(RD32IDAGToDAGISelLegacy, DEBUG_TYPE, "RD32I DAG-to-DAG ISel",
                false, false)

FunctionPass *llvm::createRD32IISelDag(RD32ITargetMachine &TM,
                                       CodeGenOptLevel OptLevel) {
  return new RD32IDAGToDAGISelLegacy(TM, OptLevel);
}
