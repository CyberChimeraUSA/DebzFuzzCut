#file(GLOB_RECURSE CORE_SOURCES
#    ${CMAKE_CURRENT_SOURCE_DIR}/**/*.cpp
#)
file(GLOB_RECURSE CORE_SOURCES CONFIGURE_DEPENDS
  ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp
)

add_library(DebsCore STATIC ${CORE_SOURCES})

target_include_directories(DebsCore PUBLIC 
${CMAKE_SOURCE_DIR}/Headers
${COMMON_INCLUDE_DIR}
)

target_link_libraries(DebsCore PUBLIC
  sqlite3_local
  capstone
  spdlog::spdlog
  nlohmann_json::nlohmann_json
)
#file(GLOB_RECURSE CORE_SOURCES CONFIGURE_DEPENDS
#    ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp
#)

#add_library(DebsCore STATIC ${CORE_SOURCES})

#target_include_directories(DebsCore PUBLIC
#    ${COMMON_INCLUDE_DIR}
#    ${SQLITE_DIR}
#    ${CAPSTONE_DIR}/include
#    ${SPDLOG_DIR}
#    ${NLOHMANN_DIR}
#    ${SQLITEORM_DIR}
#)

#if(WIN32)
#    target_link_libraries(DebsCore PUBLIC
#        sqlite3_local
#        $<$<CONFIG:Debug>:${CAPSTONE_DIR}/Debug/capstone.lib>
#        $<$<CONFIG:Release>:${CAPSTONE_DIR}/Release/capstone.lib>
#    )
#elseif(UNIX)
#    target_link_libraries(DebsCore PUBLIC
#        sqlite3_local
#        $<$<CONFIG:Debug>:${CAPSTONE_DIR}/Debug/libcapstone.a>
#        $<$<CONFIG:Release>:${CAPSTONE_DIR}/Release/libcapstone.a>
#    )
#endif()