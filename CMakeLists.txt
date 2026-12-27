cmake_minimum_required(VERSION 3.16)
project(DebzFuzzCut VERSION 1.0)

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



include(FetchContent)

# Shared settings
set(FETCHCONTENT_QUIET OFF)
set(BUILD_SHARED_LIBS OFF)   # static deps everywhere

# --- SQLite (amalgamation is a zip, not a git repo) ---
FetchContent_Declare(sqlite_amalgamation
  URL      https://www.sqlite.org/2026/sqlite-amalgamation-3550000.zip
  URL_HASH SHA3_256=d1ae05ff834bde94ce8d795034d3727ea12fae09711b96703539ba580b824214
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(sqlite_amalgamation)

add_library(sqlite3_local STATIC ${sqlite_amalgamation_SOURCE_DIR}/sqlite3.c)
target_compile_definitions(sqlite3_local PRIVATE
  SQLITE_THREADSAFE=1
  SQLITE_ENABLE_JSON1
)
target_include_directories(sqlite3_local PUBLIC ${sqlite_amalgamation_SOURCE_DIR})

# --- Capstone ---
set(CAPSTONE_BUILD_TESTS  OFF CACHE BOOL "" FORCE)
set(CAPSTONE_BUILD_CSTOOL OFF CACHE BOOL "" FORCE)
FetchContent_Declare(capstone
  GIT_REPOSITORY https://github.com/capstone-engine/capstone.git
  GIT_TAG        5.0.6
  GIT_SHALLOW    TRUE
)

# --- spdlog ---
FetchContent_Declare(spdlog
  GIT_REPOSITORY https://github.com/gabime/spdlog.git
  GIT_TAG        v1.15.3
  GIT_SHALLOW    TRUE
)

# --- nlohmann/json ---
FetchContent_Declare(nlohmann_json
  GIT_REPOSITORY https://github.com/nlohmann/json.git
  GIT_TAG        v3.12.0
  GIT_SHALLOW    TRUE
)

# --- GoogleTest (only needed for tests) ---
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)  # avoids MSVC CRT mismatch
FetchContent_Declare(googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG        v1.17.0
  GIT_SHALLOW    TRUE
)

FetchContent_MakeAvailable(capstone spdlog nlohmann_json googletest)
# ---------------------------------------------------
# External directories
# ---------------------------------------------------
#set(EXTERNALS_DIR       ${CMAKE_SOURCE_DIR}/Externals)
set(COMMON_INCLUDE_DIR  ${CMAKE_SOURCE_DIR}/Headers)

#set(SQLITE_DIR      ${EXTERNALS_DIR}/SQLiteAmalgamation_3.51.1)
#set(CAPSTONE_DIR    ${EXTERNALS_DIR}/Capstone_5.0.6)
#set(SPDLOG_DIR      ${EXTERNALS_DIR}/Spdlog_1.15.3)
#set(NLOHMANN_DIR    ${EXTERNALS_DIR}/Nlohmann_3.12.0)
#set(SQLITEORM_DIR   ${EXTERNALS_DIR}/SqliteOrm_1.9.1)
#set(FTXUI_DIR       ${EXTERNALS_DIR}/FTXUI_6.1.9)
#set(GTEST_DIR       ${EXTERNALS_DIR}/GoogleTest_1.17.0)

# ---------------------------------------------------
# SQLite (compiled once here, shared everywhere)
# ---------------------------------------------------
#add_library(sqlite3_local STATIC ${SQLITE_DIR}/sqlite3.c)
#target_compile_definitions(sqlite3_local PRIVATE
#    SQLITE_THREADSAFE=1
#    SQLITE_ENABLE_JSON1
#)
#target_include_directories(sqlite3_local PUBLIC ${SQLITE_DIR})

# ---------------------------------------------------
# Subdirectories (DebsCore is defined inside Source/)
# ---------------------------------------------------
add_subdirectory(Source)                  # builds DebsCore library
add_subdirectory(Projects/DebzFuzzCut)    # builds the executable
add_subdirectory(Tests)                   # builds test executables