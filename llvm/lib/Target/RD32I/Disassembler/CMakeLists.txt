add_llvm_component_library(LLVMRD32IDisassembler
  RD32IDisassembler.cpp

  DEPENDS
  RD32ICommonTableGen

  LINK_COMPONENTS
  MC
  MCDisassembler
  RD32IDesc
  RD32IInfo
  Support

  ADD_TO_COMPONENT
  RD32I
)
