add_llvm_component_library(LLVMRD32IAsmParser
  RD32IAsmParser.cpp

  DEPENDS
  RD32ICommonTableGen

  LINK_COMPONENTS
  MC
  MCParser
  RD32IDesc
  RD32IInfo
  Support

  ADD_TO_COMPONENT
  RD32I
)
