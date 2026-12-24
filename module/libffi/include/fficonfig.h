/** @file
 *  what libffi's configure script finds out, for the platforms we support.
 *  @remark when you upgrade libffi, run its configure on each platform and compare the output with this.
 */
#ifndef FFICONFIG_H // the assembler can't read `#pragma once`, which stays after preprocessing.
#define FFICONFIG_H

#define PACKAGE "libffi"
#define EH_FRAME_FLAGS "a"
#define STDC_HEADERS 1
#define HAVE_INTTYPES_H 1
#define HAVE_MEMCPY 1
#define HAVE_STDINT_H 1
#define HAVE_STDIO_H 1
#define HAVE_STDLIB_H 1
#define HAVE_STRING_H 1
#define HAVE_SYS_STAT_H 1
#define HAVE_SYS_TYPES_H 1
#define SIZEOF_DOUBLE 8
#define SIZEOF_SIZE_T 8

#ifdef _WIN32
#    define SIZEOF_LONG_DOUBLE 8
#else
#    define HAVE_ALLOCA_H 1
#    define HAVE_AS_CFI_PSEUDO_OP 1
#    define HAVE_DLFCN_H 1
#    define HAVE_HIDDEN_VISIBILITY_ATTRIBUTE 1
#    define HAVE_INT128 1
#    define HAVE_MKOSTEMP 1
#    define HAVE_RO_EH_FRAME 1
#    define HAVE_STRINGS_H 1
#    define HAVE_UNISTD_H 1
#endif

#ifdef __APPLE__
#    define SYMBOL_UNDERSCORE 1
#    ifdef __aarch64__
#        define FFI_EXEC_TRAMPOLINE_TABLE 1
#        define SIZEOF_LONG_DOUBLE 8
#    else
#        define FFI_MMAP_EXEC_WRIT 1
#    endif
#endif

#ifdef __linux__
#    define FFI_EXEC_STATIC_TRAMP 1
#    define HAVE_MEMFD_CREATE 1
#endif

#ifdef __x86_64__
#    define HAVE_AS_X86_64_UNWIND_SECTION_TYPE 1
#    define HAVE_AS_X86_PCREL 1
#endif

#ifndef SIZEOF_LONG_DOUBLE
#    define HAVE_LONG_DOUBLE 1
#    define SIZEOF_LONG_DOUBLE 16
#endif

#ifdef HAVE_HIDDEN_VISIBILITY_ATTRIBUTE
#    ifdef LIBFFI_ASM
#        ifdef __APPLE__
#            define FFI_HIDDEN(name) .private_extern name
#        else
#            define FFI_HIDDEN(name) .hidden name
#        endif
#    else
#        define FFI_HIDDEN __attribute__((visibility("hidden")))
#    endif
#else
#    ifdef LIBFFI_ASM
#        define FFI_HIDDEN(name)
#    else
#        define FFI_HIDDEN
#    endif
#endif

#endif
