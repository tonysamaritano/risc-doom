add_llvm_component_library(LLVMRD32IInfo
  RD32ITargetInfo.cpp

  LINK_COMPONENTS
  MC
  Support

  ADD_TO_COMPONENT
  RD32I
)
