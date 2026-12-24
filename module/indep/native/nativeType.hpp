/// @file
#pragma once

#include "indep/common.hpp"
#include "indep/def.hpp"
#include "indep/macro.hpp"
#include <memory>
#include <vector>

namespace by {

    /** @ingroup indep
     *  @brief how a type of C is laid out on the current platform
     *  @details either a scalar or a struct of other types. a struct is padded as the C compiler of the platform
     *  does. copying is cheap, as copies share the layout.
     */
    class _nout nativeType {
        BY(ME(nativeType))
        friend class nativeCall;

    public:
        enum kind { // the implementation depends on this order.
            NONE,   // `void`
            BOOL8,
            SINT8,
            UINT8,
            SINT16,
            UINT16,
            SINT32,
            UINT32,
            SINT64,
            UINT64,
            FLT32,
            FLT64,
            PTR,
            STRUCT
        };

    public:
        /** @param scalar should not be STRUCT. it's an invalid type then. */
        nativeType(kind scalar = NONE);

    public:
        /** @param size in bytes. it's one of 1, 2, 4 and 8. */
        static me makeInt(size_t size, nbool isSigned);
        /** @remark not a constructor, because `nativeType({x})` would silently mean the scalar `x`. */
        static me makeStruct(const std::vector<nativeType>& fields);

        /** @return false for a struct without any field, or having an invalid one. */
        nbool isValid() const;
        kind getKind() const;
        ncnt getSize() const;
        ncnt getAlign() const;
        /** @return the distance in bytes of each field from the beginning of the struct. */
        const std::vector<ncnt>& getOffsets() const;

    private:
        struct layout;
        std::shared_ptr<const layout> _layout;
    };
} // namespace by
