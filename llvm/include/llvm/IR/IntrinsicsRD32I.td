//===- IntrinsicsRD32I.td - RISC-DOOM intrinsics ------------*- tablegen -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

let TargetPrefix = "rd32i" in {
  def int_rd32i_d_fixmul : ClangBuiltin<"__builtin_rd32i_d_fixmul">,
    DefaultAttrsIntrinsic<[llvm_i32_ty], [llvm_i32_ty, llvm_i32_ty],
                          [IntrNoMem, IntrSpeculatable, Commutative]>,
    RequiresTargetFeatures<"dfix">;
  def int_rd32i_d_fixdiv : ClangBuiltin<"__builtin_rd32i_d_fixdiv">,
    DefaultAttrsIntrinsic<[llvm_i32_ty], [llvm_i32_ty, llvm_i32_ty],
                          [IntrNoMem, IntrSpeculatable]>,
    RequiresTargetFeatures<"dfix">;
  def int_rd32i_d_spot : ClangBuiltin<"__builtin_rd32i_d_spot">,
    DefaultAttrsIntrinsic<[llvm_i32_ty], [llvm_i32_ty],
                          [IntrNoMem, IntrSpeculatable]>,
    RequiresTargetFeatures<"dspot">;
  // Read at (base + byte offset) modulo 2^32. Without a known offset this
  // can alias any address. Volatile C reads use the ordinary load path.
  def int_rd32i_d_lbux : ClangBuiltin<"__builtin_rd32i_d_lbux">,
    DefaultAttrsIntrinsic<[llvm_i32_ty], [llvm_ptr_ty, llvm_i32_ty],
                          [IntrReadMem, NoCapture<ArgIndex<0>>]>,
    RequiresTargetFeatures<"dlbux">;
}
