/// @file
#pragma once

#include "indep/native/nativeType.hpp"

namespace by {

    /** @ingroup indep
     *  @brief calls a C function whose signature is only known at runtime
     *  @details holds the signature, not the address. so one instance works for every function of the signature.
     *  @code
     *      // double pow(double, double)
     *      nativeCall sig(nativeType::FLT64, {nativeType::FLT64, nativeType::FLT64});
     *      double x = 2, y = 10, ret = 0;
     *      void* args[] = {&x, &y};
     *      sig.call((void*) &pow, &ret, args);
     *  @endcode
     */
    class _nout nativeCall {
        BY(ME(nativeCall))
        friend class nativeClosure; // for `_cif`

    public:
        nativeCall(const nativeType& ret, const std::vector<nativeType>& params);
        /**
         * @brief for a variadic function like `printf`
         * @param fixedCnt how many of @p params come before `...`.
         */
        nativeCall(const nativeType& ret, const std::vector<nativeType>& params, ncnt fixedCnt);

    public:
        /** @return whether there is an implementation for the current platform. */
        static nbool isSupported();

        /** @return false if the platform isn't supported, or one of the types is invalid. */
        nbool isValid() const;
        const nativeType& getRet() const;
        const std::vector<nativeType>& getParams() const;

        /**
         * @param func address of a function which really has this signature. nobody can verify it.
         * @param ret where to store the result, as large as @ref getRet(). it can be null to ignore the result.
         * @param args points to each argument, as many as @ref getParams().
         * @return false if this isn't valid. the function isn't called then.
         */
        nbool call(void* func, void* ret, void** args) const;

    private:
        void _init(ncnt fixedCnt, nbool isVariadic);

    private:
        struct cif;
        nativeType _ret;
        std::vector<nativeType> _params;
        std::shared_ptr<cif> _cif;
    };
} // namespace by
