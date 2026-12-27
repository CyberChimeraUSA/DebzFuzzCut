cmake_minimum_required(VERSION 3.16)
project(DebsFuzzCut VERSION 1.0 LANGUAGES CXX ASM_MASM)
#project(DebsFuzzCut LANGUAGES CXX ASM_MASM)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---------------------------------------------------
# Compiler flags (global)
# ---------------------------------------------------
if(MSVC)
    add_compile_options(/utf-8)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    #set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")
 endif()

# ---------------------------------------------------
# External directories
# ---------------------------------------------------
set(EXTERNALS_DIR       ${CMAKE_SOURCE_DIR}/Externals)
set(COMMON_INCLUDE_DIR  ${CMAKE_SOURCE_DIR}/Headers)

set(SPDLOG_DIR      ${EXTERNALS_DIR}/Spdlog_1.15.3)



# ---------------------------------------------------
# Subdirectories (DebsCore is defined inside Source/)
# ---------------------------------------------------
add_subdirectory(Libraries)                  # builds CodeUnderTest library
add_subdirectory(Assembly)                  # builds CodeUnderTest Assembly
add_subdirectory(Source)                  # builds CodeUnderTest library
