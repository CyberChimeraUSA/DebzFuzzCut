
if(WIN32)

add_library(AssemblyWindowsDefaultsOrdinalsLib SHARED
    Windows/AssemblyWindowsDefaultsOrdinalsLib.asm
)

target_link_options(AssemblyWindowsDefaultsOrdinalsLib PRIVATE
    /DEF:${CMAKE_CURRENT_SOURCE_DIR}/Windows/AssemblyWindowsDefaultsOrdinalsLib.def
    /ENTRY:DllMain
)
set_target_properties(AssemblyWindowsDefaultsOrdinalsLib PROPERTIES
    LINKER_LANGUAGE CXX
    LINK_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/Windows/AssemblyWindowsDefaultsOrdinalsLib.def
)

add_library(AssemblyWindowsDefaultsLib SHARED
    Windows/AssemblyWindowsDefaultsLib.asm
)

target_link_options(AssemblyWindowsDefaultsLib PRIVATE
    /DEF:${CMAKE_CURRENT_SOURCE_DIR}/Windows/AssemblyWindowsDefaultsLib.def
    /ENTRY:DllMain
)
set_target_properties(AssemblyWindowsDefaultsLib PROPERTIES
    LINKER_LANGUAGE CXX
    LINK_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/Windows/AssemblyWindowsDefaultsLib.def
)

elseif(UNIX)

endif()