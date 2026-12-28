cmake_minimum_required(VERSION 3.16)

project(BismuthCompiler 
    VERSION 0.22.0
    LANGUAGES CXX
    DESCRIPTION "Bismuth: a compiler developed in C++ and LLVM"
)

# NOME DEL PROGETTO : BISMUTH-COMPILER

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# BUILD CONFIGURATION

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

# PROJECT CONFIGURATION

configure_file(
    ${CMAKE_SOURCE_DIR}/compiler/config/version.h.in
    ${CMAKE_BINARY_DIR}/generated/version.h
)

# FIND PACKAGES

if(NOT LLVM_DIR)
    set(LLVM_DIR "C:/llvm-install/lib/cmake/llvm" CACHE PATH "C:/llvm-install/lib/cmake/llvm/LLVMConfig.cmake")
endif()

find_package(LLVM REQUIRED CONFIG)


# BISMUTH SOURCE LIBRARY

add_library(BismuthCore STATIC

  compiler/codegen/codegenerator.cpp 
  compiler/codegen/codegenerator.h 
  compiler/codegen/build.cpp
  compiler/codegen/stacks/codegen_scopestack.h
  compiler/codegen/stacks/loop_stack.h
  compiler/codegen/linker/linker.h
  compiler/codegen/linker/linker.cpp
  
  compiler/core/AbstractSintaxTree.h 
  compiler/core/keywords.h 
  compiler/core/symbols.h 
  compiler/core/tokens.h 
  compiler/core/types.h

  compiler/core/types/include.h
  compiler/core/types/details/table.h
  compiler/core/types/details/promotion.h
  compiler/core/types/details/operators.h
  compiler/core/types/details/operators.cpp

  compiler/driver/compilerdriver.cpp 
  compiler/driver/compilerdriver.h 
  compiler/driver/flags.h 
  compiler/driver/options.h
  compiler/driver/commandlineparser/commandlineparser.h 
  compiler/driver/commandlineparser/commandlineparser.cpp

  compiler/errors/errorlog.cpp 
  compiler/errors/errorlog.h
  compiler/errors/recovery/recoveryhandler.cpp 
  compiler/errors/recovery/recoveryhandler.h

  compiler/sourcemanager/sourcemanager.h
  compiler/sourcemanager/sourcemanager.cpp

  compiler/preprocessor/preprocessor.h
  compiler/preprocessor/preprocessor.cpp

  compiler/lexer/lexer.cpp 
  compiler/lexer/lexer.h
  compiler/lexer/lexemes.h

  compiler/parser/parser.cpp 
  compiler/parser/parser.h

  compiler/semantics/semanticanalyzer.cpp 
  compiler/semantics/semanticanalyzer.h
  compiler/semantics/toplevel-rules.h

  compiler/utils/ansi/ansi.h 
  compiler/utils/ansi/ansi.cpp
  compiler/utils/visitor/template_visitor.h
  compiler/utils/stack/template_stack.h 
  compiler/utils/stack/scope_stack.h
  compiler/utils/namespace/namespace_table.h
  compiler/utils/pretty_print/prettyprint.h
  compiler/utils/pretty_print/ast.h
  compiler/utils/pretty_print/tokens.h
)


# INCLUDE DIRECTORIES

target_include_directories(BismuthCore PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/compiler
)

target_include_directories(BismuthCore PUBLIC ${CMAKE_BINARY_DIR}/generated)

target_include_directories(BismuthCore PUBLIC ${LLVM_INCLUDE_DIRS})
target_compile_definitions(BismuthCore PUBLIC ${LLVM_DEFINITIONS})

target_compile_options(BismuthCore PRIVATE -ffunction-sections -fdata-sections)


# INCLUDE LLVM COMPONENTS

llvm_map_components_to_libnames(LLVM_LIBS
    Core
    Support
    IRReader
    Target
    MC
    CodeGen
    X86CodeGen
    X86Desc
    X86Info
    X86AsmParser
)

target_link_libraries(BismuthCore PUBLIC ${LLVM_LIBS})


# BISMUTH COMPILER EXECUTABLE

add_executable(Bismuth 
  main.cpp
)

target_link_libraries(Bismuth PRIVATE BismuthCore)
target_link_options(Bismuth PRIVATE -Wl,--gc-sections)

if(WIN32)
    target_link_options(Bismuth PRIVATE -static)
else()
    # su linux, alcune dipendenze di llvm devono essere linkate dinamicamente
    target_link_options(Bismuth PRIVATE -static-libgcc -static-libstdc++)
endif()


# ADD BSM RUNTIMES

add_subdirectory(runtime)


# BISMUTH TESTING

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    set(TEST_MODE ON)
else()
    set(TEST_MODE OFF)
endif()

option(BUILD_TESTING "Build tests" ${TEST_MODE})

if(BUILD_TESTING)
    #enable_testing()
    #add_subdirectory(tests)
endif()


# COMPILE DEFINITIONS AND MACROS

target_compile_definitions(Bismuth PRIVATE
    $<$<CONFIG:Debug>:DEBUG_MACRO>
    $<$<CONFIG:Release>:RELEASE_MACRO>
)

if(NOT CMAKE_BUILD_TYPE OR CMAKE_BUILD_TYPE STREQUAL "Release")
    set(EXE_SUFFIX "")
else()
    set(EXE_SUFFIX "_${CMAKE_BUILD_TYPE}")
endif()

set_target_properties(Bismuth PROPERTIES OUTPUT_NAME "bismuth${EXE_SUFFIX}")


# POST-BUILD CONFIGURATION (THIRD-PARTY)

# Il linker lld viene copiato nella folder bin/lld/
# In build linux, la cartella lld/libs non è necessaria e pertanto non copiata

if(WIN32)
    set(LLD_FILE lld-link.exe)
    set(LLD_LIBS_FOLDER libs-win)
else()
    set(LLD_FILE ld.lld)
    set(LLD_LIBS_FOLDER libs-linux)
endif()

# copia delle librerie per lld in bin/libs
add_custom_command(TARGET Bismuth POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/third_party/lld/${LLD_LIBS_FOLDER}"
        "$<TARGET_FILE_DIR:Bismuth>/libs"
)

# copia del linker in bin/
add_custom_command(TARGET Bismuth POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/third_party/lld/${LLD_FILE}" # lld executable
        "$<TARGET_FILE_DIR:Bismuth>/${LLD_FILE}"
)

include(GNUInstallDirs)

install(TARGETS Bismuth
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
