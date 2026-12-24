#include "indep/native/ffi.hpp"
#include <cstdint>

namespace by {

    BY(DEF_ME(nativeType))

    namespace {
        ffi_type* const FFI_TYPES[] = {&ffi_type_void, &ffi_type_uint8, &ffi_type_sint8, &ffi_type_uint8,
            &ffi_type_sint16, &ffi_type_uint16, &ffi_type_sint32, &ffi_type_uint32, &ffi_type_sint64, &ffi_type_uint64,
            &ffi_type_float, &ffi_type_double, &ffi_type_pointer};
    }

    me::nativeType(kind scalar) {
        auto new1 = std::make_shared<layout>();
        new1->type = scalar;
        new1->isValid = scalar < STRUCT;
        new1->ffi = new1->isValid ? FFI_TYPES[scalar] : nullptr;
        _layout = new1;
    }

    me me::makeInt(size_t size, nbool isSigned) {
        nint ret = isSigned ? SINT8 : UINT8;
        for(size_t n = 1; n < size; n *= 2)
            ret += SINT16 - SINT8;
        return (kind) ret;
    }

    me me::makeStruct(const std::vector<nativeType>& fields) {
        auto new1 = std::make_shared<layout>();
        new1->type = STRUCT;
        new1->ffi = &new1->own;
        new1->isValid = !fields.empty();
        for(const me& e: fields) {
            if(!e.isValid() || e.getKind() == NONE) new1->isValid = false;
            new1->elements.push_back(e._layout->ffi);
            new1->fields.push_back(e._layout);
        }
        new1->elements.push_back(nullptr);
        new1->own = {0, 0, FFI_TYPE_STRUCT, new1->elements.data()};

        std::vector<size_t> offsets(fields.size());
        if(new1->isValid) new1->isValid = ffi_get_struct_offsets(FFI_DEFAULT_ABI, &new1->own, offsets.data()) == FFI_OK;
        new1->isValid = new1->isValid && new1->own.size <= (size_t) INT32_MAX;
        new1->offsets.assign(offsets.begin(), offsets.end());

        me ret;
        ret._layout = new1;
        return ret;
    }

    nbool me::isValid() const { return _layout->isValid; }

    me::kind me::getKind() const { return _layout->type; }

    ncnt me::getSize() const {
        WHEN(!isValid() || getKind() == NONE) .ret(0);
        return (ncnt) _layout->ffi->size;
    }

    ncnt me::getAlign() const {
        WHEN(!isValid() || getKind() == NONE) .ret(0);
        return (ncnt) _layout->ffi->alignment;
    }

    const std::vector<ncnt>& me::getOffsets() const { return _layout->offsets; }
} // namespace by
