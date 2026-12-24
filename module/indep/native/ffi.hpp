/** @file
 *  includes libffi, or replaces it with one which refuses everything if the platform isn't supported.
 *  what the implementations share is here too, as it depends on libffi.
 *  only the implementations of this directory may include this.
 */
#pragma once

#include "indep/native/nativeCall.hpp"
#include <vector>

#ifdef BY_HAS_LIBFFI
#    include <ffi.h>
#else
#    include <cstddef>
#    include <cstdint>

typedef uint64_t ffi_arg;
typedef int64_t ffi_sarg;

enum ffi_status {
    FFI_OK,
    FFI_BAD_ABI
};

enum ffi_abi {
    FFI_DEFAULT_ABI
};

struct ffi_type {
    size_t size;
    unsigned short alignment;
    unsigned short type;
    ffi_type** elements;
};

struct ffi_cif {};

struct ffi_closure {};

#    define FFI_TYPE_STRUCT 0
#    define FFI_FN(f) ((void (*)()) f)

inline ffi_type ffi_type_void = {1, 1, 0, nullptr}, ffi_type_uint8 = {1, 1, 0, nullptr},
                ffi_type_sint8 = {1, 1, 0, nullptr}, ffi_type_uint16 = {2, 2, 0, nullptr},
                ffi_type_sint16 = {2, 2, 0, nullptr}, ffi_type_uint32 = {4, 4, 0, nullptr},
                ffi_type_sint32 = {4, 4, 0, nullptr}, ffi_type_uint64 = {8, 8, 0, nullptr},
                ffi_type_sint64 = {8, 8, 0, nullptr}, ffi_type_float = {4, 4, 0, nullptr},
                ffi_type_double = {8, 8, 0, nullptr}, ffi_type_pointer = {sizeof(void*), sizeof(void*), 0, nullptr};

inline ffi_status ffi_get_struct_offsets(ffi_abi, ffi_type*, size_t*) { return FFI_BAD_ABI; }

inline ffi_status ffi_prep_cif(ffi_cif*, ffi_abi, unsigned, ffi_type*, ffi_type**) { return FFI_BAD_ABI; }

inline ffi_status ffi_prep_cif_var(ffi_cif*, ffi_abi, unsigned, unsigned, ffi_type*, ffi_type**) { return FFI_BAD_ABI; }

inline void ffi_call(ffi_cif*, void (*)(), void*, void**) {}

inline void* ffi_closure_alloc(size_t, void**) { return nullptr; }

inline void ffi_closure_free(void*) {}

inline ffi_status ffi_prep_closure_loc(ffi_closure*, ffi_cif*, void (*)(ffi_cif*, void*, void**, void*), void*, void*) {
    return FFI_BAD_ABI;
}
#endif

namespace by {

    struct nativeType::layout {
        kind type;
        nbool isValid;
        ffi_type* ffi; // points to `own` or one of the types libffi defines.
        ffi_type own;
        std::vector<ffi_type*> elements;
        std::vector<std::shared_ptr<const layout>> fields; // `elements` point into them.
        std::vector<ncnt> offsets;
    };

    struct nativeCall::cif {
        ffi_cif value;
        std::vector<ffi_type*> params;
    };
} // namespace by
