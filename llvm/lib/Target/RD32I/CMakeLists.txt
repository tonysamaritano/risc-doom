add_llvm_component_group(RD32I)

set(LLVM_TARGET_DEFINITIONS RD32I.td)

tablegen(LLVM RD32IGenAsmMatcher.inc -gen-asm-matcher)
tablegen(LLVM RD32IGenAsmWriter.inc -gen-asm-writer)
tablegen(LLVM RD32IGenCallingConv.inc -gen-callingconv)
tablegen(LLVM RD32IGenDAGISel.inc -gen-dag-isel)
tablegen(LLVM RD32IGenDisassemblerTables.inc -gen-disassembler)
tablegen(LLVM RD32IGenInstrInfo.inc -gen-instr-info)
tablegen(LLVM RD32IGenMCCodeEmitter.inc -gen-emitter)
tablegen(LLVM RD32IGenRegisterInfo.inc -gen-register-info)
tablegen(LLVM RD32IGenSubtargetInfo.inc -gen-subtarget)

add_public_tablegen_target(RD32ICommonTableGen)
include_directories(${CMAKE_CURRENT_BINARY_DIR} ${CMAKE_CURRENT_SOURCE_DIR})

add_llvm_target(RD32ICodeGen
  RD32IAsmPrinter.cpp
  RD32IFrameLowering.cpp
  RD32IInstrInfo.cpp
  RD32IISelDAGToDAG.cpp
  RD32IISelLowering.cpp
  RD32IRegisterInfo.cpp
  RD32ISubtarget.cpp
  RD32ITargetMachine.cpp

  LINK_COMPONENTS
  AsmPrinter
  CodeGen
  CodeGenTypes
  Core
  MC
  RD32IDesc
  RD32IInfo
  SelectionDAG
  Support
  Target
  TargetParser

  ADD_TO_COMPONENT
  RD32I
  )

add_subdirectory(AsmParser)
add_subdirectory(Disassembler)
add_subdirectory(MCTargetDesc)
add_subdirectory(TargetInfo)
