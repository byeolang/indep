/// @file
#pragma once

#include "indep/native/nativeCall.hpp"
#include <functional>

namespace by {

    /** @ingroup indep
     *  @brief a function pointer of C which runs a C++ callable
     *  @details the address is valid until this instance is destroyed.
     *  @remark the handler must not throw, since the frames of C beneath it can't be unwound.
     */
    class _nout nativeClosure {
        BY(ME(nativeClosure))

    public:
        /**
         * @param ret where to store the result, as large as the return type. it's filled with 0 at first.
         * @param args points to each argument.
         */
        typedef std::function<void(void* ret, void** args)> handler;

    public:
        nativeClosure(const nativeCall& sig, const handler& onCall);
        nativeClosure(const me& rhs) = delete;
        ~nativeClosure();

    public:
        me& operator=(const me& rhs) = delete;

    public:
        /** @return the function pointer to hand over to C, or null if it couldn't be made. */
        void* getAddr() const;

    private:
        struct impl;
        std::unique_ptr<impl> _impl;
    };
} // namespace by
