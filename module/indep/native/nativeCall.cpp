#include "indep/native/ffi.hpp"
#include <cstring>

namespace by {

    BY(DEF_ME(nativeCall))

    me::nativeCall(const nativeType& ret, const std::vector<nativeType>& params): _ret(ret), _params(params) {
        _init((ncnt) params.size(), false);
    }

    me::nativeCall(const nativeType& ret, const std::vector<nativeType>& params, ncnt fixedCnt):
        _ret(ret), _params(params) {
        _init(fixedCnt, true);
    }

    nbool me::isSupported() {
        static nbool inner = me(nativeType::NONE, {}).isValid();
        return inner;
    }

    nbool me::isValid() const { return _cif != nullptr; }

    const nativeType& me::getRet() const { return _ret; }

    const std::vector<nativeType>& me::getParams() const { return _params; }

    nbool me::call(void* func, void* ret, void** args) const {
        WHEN(!isValid() || !func) .ret(false);

        ncnt size = _ret.getSize();
        // libffi writes at least a whole register, even if the type is smaller than that.
        alignas(16) unsigned char registers[16] = {
            0,
        };
        nbool isSmall = size < (ncnt) sizeof(registers);
        std::vector<unsigned char> ignored(!isSmall && !ret ? size : 0);
        void* large = ret ? ret : ignored.data();
        void* to = isSmall ? registers : large;
        ffi_call(&_cif->value, FFI_FN(func), to, args);
        if(isSmall && ret) memcpy(ret, registers, size);
        return true;
    }

    void me::_init(ncnt fixedCnt, nbool isVariadic) {
        nbool isOk = _ret.isValid() && fixedCnt >= 0 && fixedCnt <= (ncnt) _params.size();
        auto new1 = std::make_shared<cif>();
        for(const nativeType& e: _params) {
            if(!e.isValid() || e.getKind() == nativeType::NONE) isOk = false;
            new1->params.push_back(e._layout->ffi);
        }
        WHEN(!isOk) .ret();

        unsigned len = (unsigned) _params.size();
        ffi_type* ret = _ret._layout->ffi;
        ffi_type** params = new1->params.data();
        ffi_status res = isVariadic ?
            ffi_prep_cif_var(&new1->value, FFI_DEFAULT_ABI, (unsigned) fixedCnt, len, ret, params) :
            ffi_prep_cif(&new1->value, FFI_DEFAULT_ABI, len, ret, params);
        if(res == FFI_OK) _cif = new1;
    }
} // namespace by
