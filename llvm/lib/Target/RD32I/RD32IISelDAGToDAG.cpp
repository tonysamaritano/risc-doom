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
#include "llvm/CodeGen/SelectionDAGISel.h"

using namespace llvm;

#define DEBUG_TYPE "rd32i-isel"

namespace {

class RD32IDAGToDAGISel : public SelectionDAGISel {
public:
  RD32IDAGToDAGISel(RD32ITargetMachine &TM, CodeGenOptLevel OptLevel)
      : SelectionDAGISel(TM, OptLevel) {}

private:
  void Select(SDNode *Node) override {
    if (Node->isMachineOpcode()) {
      Node->setNodeId(-1);
      return;
    }
    SelectCode(Node);
  }

#include "RD32IGenDAGISel.inc"
};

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
