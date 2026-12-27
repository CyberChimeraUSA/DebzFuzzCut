#file(GLOB_RECURSE CORE_SOURCES
#    ${CMAKE_CURRENT_SOURCE_DIR}/**/*.cpp
#)



file(GLOB_RECURSE CORE_SOURCES CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp
)

add_library(CodeUnderTest STATIC ${CORE_SOURCES})

target_include_directories(CodeUnderTest PUBLIC
    ${COMMON_INCLUDE_DIR}
    ${SPDLOG_DIR}
)

add_executable(TestCode
    CodeUnderTestV2.cpp
)



if(WIN32)
    target_link_libraries(TestCode PRIVATE TestsWindows AssemblyWindowsDefaultsLib AssemblyWindowsDefaultsOrdinalsLib CodeUnderTest )

    add_custom_command(TARGET TestCode POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        $<TARGET_RUNTIME_DLLS:TestCode>
        $<TARGET_FILE_DIR:TestCode>
        COMMAND_EXPAND_LISTS)

elseif(UNIX)
    target_link_libraries(TestCode PRIVATE CodeUnderTest)
endif()