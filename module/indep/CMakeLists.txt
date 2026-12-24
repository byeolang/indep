CMAKE_MINIMUM_REQUIRED(VERSION 3.14)

set(moduleName "indep")
message("building ${moduleName}...")

message("\tconfigure_files...")
set(defCandidates "__${moduleName}=1")
foreach(def ${defCandidates})
    message("\tadd define ${def}")
    set(defines ${defines} -D${def})
endforeach(def)
add_definitions(${defines})

#  version string: "<name> Update <x.y.z>", or just "<x.y.z>" when the host
#  project gives no VERSION_NAME.
set(BY_VER_VALUE "${BY_VER_MAJOR}.${BY_VER_MINOR}.${BY_VER_PATCH}")
if(VERSION_NAME)
    set(BY_VER_STRING "${VERSION_NAME} Update ${BY_VER_VALUE}")
else()
    set(BY_VER_STRING "${BY_VER_VALUE}")
endif()

#  commit of the top-level project, not of this copy fetched under it.
execute_process(
    COMMAND git rev-parse --short HEAD
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    OUTPUT_VARIABLE GIT_COMMIT_HASH
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET)

#  expanding:
set(configures
    "def/buildInformation.hpp.in"
)
foreach(e ${configures})
    #  extract output filepath:
    string(FIND ${e} ".in" n REVERSE)
    string(SUBSTRING ${e} 0 ${n} output_path)
    message("\texpanding ${CMAKE_CURRENT_SOURCE_DIR}/${output_path}")
    configure_file(${e} ${CMAKE_CURRENT_SOURCE_DIR}/${output_path})
endforeach(e)
#  defines:
#      define libraries:
foreach(e ${dependencies})
    message("\tlinking ${e}")
endforeach(e)
#      define sources:
file(GLOB_RECURSE sources
    "*.c"
    "*.cpp"
)
#          logging sources:
foreach(e ${sources})
    message("\tembeding ${e}")
endforeach(e)

#  execute:
IF(EMSCRIPTEN)
    add_library(${moduleName} ${sources})
ELSE(EMSCRIPTEN)
    add_library(${moduleName} SHARED ${sources})
    install(TARGETS ${moduleName} DESTINATION ${CMAKE_INSTALL_PREFIX}/lib PERMISSIONS
        OWNER_WRITE OWNER_READ OWNER_EXECUTE
        GROUP_READ GROUP_EXECUTE
        WORLD_READ WORLD_EXECUTE)
    by_package(TARGETS ${moduleName} HEADER_DIRS ${BY_MODULE_DIR})
ENDIF(EMSCRIPTEN)
set_target_properties(${moduleName} PROPERTIES SUFFIX ".${BY_LIBRARY_EXTENSION}")
target_link_libraries(${moduleName} PUBLIC ${dependencies})
if(TARGET ffi)
    target_link_libraries(${moduleName} PRIVATE ffi)
    target_compile_definitions(${moduleName} PRIVATE BY_HAS_LIBFFI)
endif()

#       let MSVC follow macro expansion of standard:
if ((MSVC) AND (MSVC_VERSION GREATER_EQUAL 1914))
    target_compile_options(${moduleName} PUBLIC "/Zc:preprocessor")
endif()

# expose module/ as the public include root.
# this is propagated via indep -> stela -> byeol.
target_include_directories(${moduleName}
    PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/..>"
        "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>"
)
