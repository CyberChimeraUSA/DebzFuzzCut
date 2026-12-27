cmake_minimum_required(VERSION 3.15)

# ---------------------------------------------------
# GoogleTest - link against pre-built binaries
# ---------------------------------------------------
include(FetchContent)
FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        v1.17.0
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

# ---------------------------------------------------
# Test executables
# ---------------------------------------------------
enable_testing()

add_executable(MessageQueuesTests
    UnitTests/MessageQueues/MessageQueuesTests.cpp
)

add_executable(MessageQueueRegistryTests
    UnitTests/DataStores/MessageQueueRegistryTests.cpp
)

add_executable(DataStoreContainerTests
    UnitTests/DataStores/DataStoreContainerTests.cpp
)

add_executable(ErrorExecutiveTests
    IntegrationTests/Executives/ErrorExecutiveTests.cpp
)

add_executable(DatabaseExecutiveTests
    IntegrationTests/Executives/DatabaseExecutiveTests.cpp
)

add_executable(DisasmExecutiveTests
    IntegrationTests/Executives/DisasmExecutiveTests.cpp
)

add_executable(ConfigExecutiveTests
    IntegrationTests/Executives/ConfigExecutiveTests.cpp
)

add_executable(WindowsReconTests
    IntegrationTests/Engines/WindowsReconTests.cpp
)

add_executable(WindowsEngineBaseClassTests
    UnitTests/Engines/WindowsEngineBaseClassTests.cpp
)

add_executable(WindowsMiscTests
    IntegrationTests/Engines/WindowsMiscTests.cpp
)

add_executable(WindowsRegSnapshotTests
    IntegrationTests/Engines/WindowsRegSnapshotTests.cpp
)

# DebsCore is defined in root cmake and carries all
# includes/libs as PUBLIC so they propagate here
target_link_libraries(MessageQueuesTests PRIVATE
    DebsCore
    gtest
    gtest_main
    gmock
)

target_link_libraries(MessageQueueRegistryTests PRIVATE
    DebsCore
    gtest
    gtest_main
    gmock
)

target_link_libraries(DataStoreContainerTests PRIVATE
    DebsCore
    gtest
    gtest_main
    gmock
)

target_link_libraries(ErrorExecutiveTests PRIVATE
    DebsCore
    gtest
    gtest_main
    gmock
)

target_link_libraries(DatabaseExecutiveTests PRIVATE
    DebsCore
    gtest
    gtest_main
    gmock
)

target_link_libraries(DisasmExecutiveTests PRIVATE
    DebsCore
    gtest
    gtest_main
    gmock
)

target_link_libraries(ConfigExecutiveTests PRIVATE
    DebsCore
    gtest
    gtest_main
    gmock
)

target_link_libraries(WindowsReconTests PRIVATE
    DebsCore
    gtest
    gtest_main
    gmock
)

target_link_libraries(WindowsEngineBaseClassTests PRIVATE
    DebsCore
    gtest
    gtest_main
    gmock
)

target_link_libraries(WindowsMiscTests PRIVATE
    DebsCore
    gtest
    gtest_main
    gmock
)

target_link_libraries(WindowsRegSnapshotTests PRIVATE
    DebsCore
    gtest
    gtest_main
    gmock
)

add_custom_command(TARGET ConfigExecutiveTests POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${CMAKE_CURRENT_SOURCE_DIR}/IntegrationTests/Executives/ConfigExecCfgFiles"
    "$<TARGET_FILE_DIR:ConfigExecutiveTests>"
    COMMENT "Copying test config file")

add_custom_command(TARGET WindowsReconTests POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${CMAKE_CURRENT_SOURCE_DIR}/IntegrationTests/Engines/ConfigEngineFiles"
    "$<TARGET_FILE_DIR:WindowsReconTests>"
    COMMENT "Copying test config file")

# ---------------------------------------------------
# Register with CTest
# ---------------------------------------------------
include(GoogleTest)
gtest_discover_tests(MessageQueuesTests)
gtest_discover_tests(MessageQueueRegistryTests)
gtest_discover_tests(DataStoreContainerTests)
gtest_discover_tests(ErrorExecutiveTests)
gtest_discover_tests(DatabaseExecutiveTests)
gtest_discover_tests(DisasmExecutiveTests)
gtest_discover_tests(ConfigExecutiveTests)
gtest_discover_tests(WindowsReconTests)
gtest_discover_tests(WindowsEngineBaseClassTests)
gtest_discover_tests(WindowsMiscTests)
gtest_discover_tests(WindowsRegSnapshotTests)
