#include "indep/native/nativeClosure.hpp"
#include "indep/native/ffi.hpp"
#include <cstring>

namespace by {

    BY(DEF_ME(nativeClosure))

    namespace {
        // C reads a whole register even for an integer smaller than that.
        void widen(nativeType::kind type, void* it) {
            switch(type) {
                case nativeType::SINT8: *(ffi_sarg*) it = *(int8_t*) it; break;
                case nativeType::SINT16: *(ffi_sarg*) it = *(int16_t*) it; break;
                case nativeType::SINT32: *(ffi_sarg*) it = *(int32_t*) it; break;
                default: break; // the rest has been filled with 0 already.
            }
        }
    } // namespace

    struct me::impl {
        impl(const nativeCall& newSig, const handler& newOnCall):
            sig(newSig), onCall(newOnCall), closure(nullptr), addr(nullptr) {
            open();
        }

        ~impl() {
            if(closure) ffi_closure_free(closure);
        }

        void open() {
            WHEN(!sig.isValid()) .ret();

            void* code = nullptr;
            closure = (ffi_closure*) ffi_closure_alloc(sizeof(ffi_closure), &code);
            WHEN(!closure) .ret();
            if(ffi_prep_closure_loc(closure, &sig._cif->value, &impl::onNative, this, code) == FFI_OK) addr = code;
        }

        static void onNative(ffi_cif*, void* ret, void** args, void* data) {
            const impl& self = *(const impl*) data;
            const nativeType& type = self.sig.getRet();
            size_t size = (size_t) type.getSize();
            if(type.getKind() != nativeType::STRUCT && size > 0 && size < sizeof(ffi_arg)) size = sizeof(ffi_arg);
            if(size > 0) memset(ret, 0, size);

            self.onCall(ret, args);
            widen(type.getKind(), ret);
        }

        nativeCall sig;
        handler onCall;
        ffi_closure* closure;
        void* addr;
    };

    me::nativeClosure(const nativeCall& sig, const handler& onCall): _impl(new impl(sig, onCall)) {}

    me::~nativeClosure() {}

    void* me::getAddr() const { return _impl->addr; }
} // namespace by
