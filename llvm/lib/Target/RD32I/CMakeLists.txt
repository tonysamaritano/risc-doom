add_llvm_component_group(RD32I)

set(LLVM_TARGET_DEFINITIONS RD32I.td)

tablegen(LLVM RD32IGenAsmMatcher.inc -gen-asm-matcher)
tablegen(LLVM RD32IGenAsmWriter.inc -gen-asm-writer)
tablegen(LLVM RD32IGenDisassemblerTables.inc -gen-disassembler)
tablegen(LLVM RD32IGenInstrInfo.inc -gen-instr-info)
tablegen(LLVM RD32IGenMCCodeEmitter.inc -gen-emitter)
tablegen(LLVM RD32IGenRegisterInfo.inc -gen-register-info)
tablegen(LLVM RD32IGenSubtargetInfo.inc -gen-subtarget)

add_public_tablegen_target(RD32ICommonTableGen)
include_directories(${CMAKE_CURRENT_BINARY_DIR} ${CMAKE_CURRENT_SOURCE_DIR})

add_subdirectory(AsmParser)
add_subdirectory(Disassembler)
add_subdirectory(MCTargetDesc)
add_subdirectory(TargetInfo)
