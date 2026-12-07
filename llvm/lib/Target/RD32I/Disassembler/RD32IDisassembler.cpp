//===-- RD32IDisassembler.cpp - RD32I disassembler ------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "MCTargetDesc/RD32ICSR.h"
#include "MCTargetDesc/RD32IMCTargetDesc.h"
#include "TargetInfo/RD32ITargetInfo.h"
#include "llvm/ADT/ArrayRef.h"
#include "llvm/MC/MCDecoder.h"
#include "llvm/MC/MCDecoderOps.h"
#include "llvm/MC/MCDisassembler/MCDisassembler.h"
#include "llvm/MC/MCInst.h"
#include "llvm/MC/MCRegisterInfo.h"
#include "llvm/MC/TargetRegistry.h"
#include "llvm/Support/Compiler.h"
#include "llvm/Support/Endian.h"
#include "llvm/Support/MathExtras.h"
#include <cstdint>

using namespace llvm;
using namespace llvm::MCD;

#define DEBUG_TYPE "rd32i-disassembler"

using DecodeStatus = MCDisassembler::DecodeStatus;

namespace {

class RD32IDisassembler : public MCDisassembler {
public:
  using MCDisassembler::MCDisassembler;

  DecodeStatus getInstruction(MCInst &MI, uint64_t &Size,
                              ArrayRef<uint8_t> Bytes, uint64_t Address,
                              raw_ostream &CStream) const override;
};

} // namespace

static DecodeStatus DecodeGPRRegisterClass(MCInst &MI, unsigned RegNo,
                                           uint64_t Address,
                                           const MCDisassembler *Decoder) {
  const MCRegisterClass &GPR = getRD32IMCRegisterClass(RD32I::GPRRegClassID);
  if (RegNo >= GPR.getNumRegs())
    return MCDisassembler::Fail;
  MI.addOperand(MCOperand::createReg(GPR.getRegister(RegNo)));
  return MCDisassembler::Success;
}

static DecodeStatus decodeSImm12(MCInst &MI, unsigned Value, uint64_t Address,
                                 const MCDisassembler *Decoder) {
  MI.addOperand(MCOperand::createImm(SignExtend32<12>(Value)));
  return MCDisassembler::Success;
}

static DecodeStatus decodeBranchTarget(MCInst &MI, unsigned Value,
                                       uint64_t Address,
                                       const MCDisassembler *Decoder) {
  MI.addOperand(MCOperand::createImm(2 * SignExtend32<12>(Value)));
  return MCDisassembler::Success;
}

static DecodeStatus decodeJumpTarget(MCInst &MI, unsigned Value,
                                     uint64_t Address,
                                     const MCDisassembler *Decoder) {
  MI.addOperand(MCOperand::createImm(2 * SignExtend32<20>(Value)));
  return MCDisassembler::Success;
}

static DecodeStatus decodeCSRRead(MCInst &MI, unsigned Value, uint64_t Address,
                                  const MCDisassembler *Decoder) {
  if (!RD32I::isCSRAddress(Value))
    return MCDisassembler::Fail;
  MI.addOperand(MCOperand::createImm(Value));
  return MCDisassembler::Success;
}

static DecodeStatus decodeCSRWrite(MCInst &MI, unsigned Value, uint64_t Address,
                                   const MCDisassembler *Decoder) {
  if (!RD32I::isWritableCSR(Value))
    return MCDisassembler::Fail;
  MI.addOperand(MCOperand::createImm(Value));
  return MCDisassembler::Success;
}

#include "RD32IGenDisassemblerTables.inc"

DecodeStatus RD32IDisassembler::getInstruction(MCInst &MI, uint64_t &Size,
                                               ArrayRef<uint8_t> Bytes,
                                               uint64_t Address,
                                               raw_ostream &CStream) const {
  Size = 0;
  if (Bytes.size() < sizeof(uint32_t))
    return MCDisassembler::Fail;

  Size = sizeof(uint32_t);
  return decodeInstruction(DecoderTable32, MI,
                           support::endian::read32le(Bytes.data()), Address,
                           this, STI);
}

static MCDisassembler *createRD32IDisassembler(const Target &,
                                               const MCSubtargetInfo &STI,
                                               MCContext &Ctx) {
  return new RD32IDisassembler(STI, Ctx);
}

extern "C" LLVM_ABI LLVM_EXTERNAL_VISIBILITY void
LLVMInitializeRD32IDisassembler() {
  TargetRegistry::RegisterMCDisassembler(getTheRD32ITarget(),
                                         createRD32IDisassembler);
}
