
if(WIN32)
    file(GLOB_RECURSE CORE_SOURCES CONFIGURE_DEPENDS
        ${CMAKE_CURRENT_SOURCE_DIR}/Windows/*.cpp
    )

    add_library(TestsWindows SHARED
        Windows/WindowsABI.cpp Windows/TestHelloWorld.cpp Windows/DllMain.cpp
    )

 #   target_compile_definitions(TestsWindows PRIVATE
 #   DLLX64_EXPORTS
 #   )

elseif(UNIX)

endif()