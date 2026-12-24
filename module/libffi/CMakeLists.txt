CMAKE_MINIMUM_REQUIRED(VERSION 3.14)
include(FetchContent) # requires 3.14

# libffi calls C functions whose signature is only known at runtime. it's linked statically, so users have
# nothing to install.
#
# it ships neither CMake files nor a static library for MSVC, so this file does what its configure script does
# for the platforms we support. `include/fficonfig.h` has the rest.
set(moduleName "ffi")

#  architecture:
set(arch ${CMAKE_SYSTEM_PROCESSOR})
if(MSVC)
    set(arch ${CMAKE_C_COMPILER_ARCHITECTURE_ID})
elseif(CMAKE_OSX_ARCHITECTURES)
    set(arch ${CMAKE_OSX_ARCHITECTURES})
endif()
string(TOLOWER "${arch}" arch)

if(EMSCRIPTEN)
    set(arch "wasm")
elseif(arch MATCHES "^(x86_64|amd64|x64)$")
    set(arch "x64")
elseif(arch MATCHES "^(aarch64|arm64)$")
    set(arch "arm64")
endif()

#  sources per platform:
set(HAVE_LONG_DOUBLE 0)
set(FFI_EXEC_TRAMPOLINE_TABLE 0)
if(WIN32 AND MSVC AND arch STREQUAL "x64")
    set(TARGET X86_WIN64)
    set(archDir x86)
    set(archSources ffiw64.c)
    set(masmSource win64_intel.S)
elseif(WIN32 AND MSVC AND arch STREQUAL "arm64")
    set(TARGET ARM_WIN64)
    set(archDir aarch64)
    set(archSources ffi.c)
    set(masmSource win64_armasm.S)
elseif(UNIX AND arch STREQUAL "x64")
    set(TARGET X86_64)
    set(archDir x86)
    set(archSources ffi64.c unix64.S ffiw64.c win64.S)
    set(HAVE_LONG_DOUBLE 1)
elseif(UNIX AND arch STREQUAL "arm64")
    set(TARGET AARCH64)
    set(archDir aarch64)
    set(archSources ffi.c sysv.S)
    if(APPLE)
        set(FFI_EXEC_TRAMPOLINE_TABLE 1)
    else()
        set(HAVE_LONG_DOUBLE 1)
    endif()
else()
    message("\tlibffi: ${CMAKE_SYSTEM_NAME} on ${arch} isn't supported. calling native functions is disabled.")
    return()
endif()

message("building ${moduleName} for ${TARGET}...")

set(FFI_VERSION_STRING 3.8.3)
set(FFI_VERSION_NUMBER 30803)
set(VERSION ${FFI_VERSION_STRING})
FetchContent_Declare(
    libffi_dep
    URL https://github.com/libffi/libffi/releases/download/v${VERSION}/libffi-${VERSION}.tar.gz
    URL_HASH SHA256=ec4eced49619165c5a18a66b00a0a501250e74eb1b0e7b6547c8beabf95a98e2)
FetchContent_MakeAvailable(libffi_dep)

set(root ${libffi_dep_SOURCE_DIR})
set(generated ${CMAKE_CURRENT_BINARY_DIR}/include)
configure_file(${root}/include/ffi.h.in ${generated}/ffi.h @ONLY)

set(sources
    ${root}/src/prep_cif.c
    ${root}/src/types.c
    ${root}/src/raw_api.c
    ${root}/src/java_raw_api.c
    ${root}/src/closures.c
    ${root}/src/tramp.c)
foreach(e ${archSources})
    list(APPEND sources ${root}/src/${archDir}/${e})
endforeach(e)

set(includes ${CMAKE_CURRENT_SOURCE_DIR}/include ${generated} ${root}/include ${root}/src/${archDir} ${root}/src)

if(MSVC)
    # MASM doesn't know C macros, so the C preprocessor should expand them first.
    set(masmOutput ${CMAKE_CURRENT_BINARY_DIR}/${masmSource}.asm)
    set(includeFlags)
    foreach(e ${includes})
        list(APPEND includeFlags /I${e})
    endforeach(e)
    add_custom_command(
        OUTPUT ${masmOutput}
        COMMAND ${CMAKE_C_COMPILER} /nologo /P /EP /TC /Fi${masmOutput} /DFFI_STATIC_BUILD ${includeFlags}
                ${root}/src/${archDir}/${masmSource}
        DEPENDS ${root}/src/${archDir}/${masmSource}
        VERBATIM)
    if(arch STREQUAL "arm64")
        enable_language(ASM_MARMASM)
    else()
        enable_language(ASM_MASM)
    endif()
    list(APPEND sources ${masmOutput})
else()
    enable_language(ASM)
endif()

add_library(${moduleName} STATIC ${sources})
set_target_properties(${moduleName} PROPERTIES
    POSITION_INDEPENDENT_CODE ON
    # another library loaded by a program may bring its own libffi. they shouldn't be mixed.
    C_VISIBILITY_PRESET hidden)
target_compile_definitions(${moduleName} PUBLIC FFI_STATIC_BUILD)
target_include_directories(${moduleName} PRIVATE ${includes} INTERFACE ${generated} ${root}/src/${archDir})
if(MSVC)
    target_compile_options(${moduleName} PRIVATE $<$<COMPILE_LANGUAGE:C>:/w>)
else()
    target_compile_options(${moduleName} PRIVATE -w)
endif()
