add_llvm_component_library(LLVMRD32IDesc
  RD32IAsmBackend.cpp
  RD32IELFObjectWriter.cpp
  RD32IInstPrinter.cpp
  RD32IMCCodeEmitter.cpp
  RD32IMCTargetDesc.cpp

  DEPENDS
  RD32ICommonTableGen

  LINK_COMPONENTS
  MC
  RD32IInfo
  Support
  TargetParser

  ADD_TO_COMPONENT
  RD32I
)
