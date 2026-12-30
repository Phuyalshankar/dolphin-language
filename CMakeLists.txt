cmake_minimum_required(VERSION 3.15)
project(dolphin VERSION 2.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Compiler warnings and options
if(MSVC)
    add_compile_options(/W4 /EHsc)
else()
    add_compile_options(-Wall -Wextra -Wno-unused-parameter -pthread)
endif()

# Include directories
include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/include/dolphin
    ${CMAKE_CURRENT_SOURCE_DIR}
)

# Core Compiler Library Sources
set(DOLPHIN_COMPILER_SRCS
    src/compiler/lexer.cpp
    src/compiler/parser.cpp
    src/compiler/checker.cpp
    src/compiler/generator.cpp
    src/compiler/lib_parser.cpp
    src/compiler/utils.cpp
)

add_library(dolphin_compiler_static STATIC ${DOLPHIN_COMPILER_SRCS})

# Dolphin Main CLI Executable
set(DOLPHIN_CLI_SRCS
    src/cli/dolphin.cpp
    src/cli/repl.cpp
    src/cli/toolchain_installer.cpp
    src/cli/mcu_toolchain.cpp
    src/cli/library_manager.cpp
    src/cli/native_flasher.cpp
)

add_executable(dolphin ${DOLPHIN_CLI_SRCS})
target_link_libraries(dolphin PRIVATE dolphin_compiler_static)

if(WIN32)
    target_link_libraries(dolphin PRIVATE ws2_32)
else()
    target_link_libraries(dolphin PRIVATE pthread)
endif()

# Standalone Transpiler Binary
add_executable(transpiler src/compiler/transpiler.cpp)
target_link_libraries(transpiler PRIVATE dolphin_compiler_static)

# Installation targets
include(GNUInstallDirs)
install(TARGETS dolphin transpiler DESTINATION ${CMAKE_INSTALL_BINDIR})
install(DIRECTORY include/dolphin DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(FILES dolphin_runtime.hpp dolphin_hardware_runtime.hpp DESTINATION ${CMAKE_INSTALL_DATADIR}/dolphin)
install(DIRECTORY runtime/ DESTINATION ${CMAKE_INSTALL_DATADIR}/dolphin/runtime)
