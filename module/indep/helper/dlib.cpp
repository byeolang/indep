#include "indep/helper/dlib.hpp"
#include "indep/helper/typeTrait.hpp"
#ifndef BY_BUILD_PLATFORM_IS_WINDOWS
#    include <dirent.h> // not compatible to winOs
#    include <dlfcn.h>
#endif

namespace by {

    BY(DEF_ME(dlib))

    me::dlib(): _handle(nullptr) {}

    me::dlib(const char* path): me(std::string(path)) {}

    me::dlib(const std::string& path): _path(path), _handle(nullptr) {}

    me::dlib(const me& rhs): _path(rhs._path), _handle(rhs._handle) {
        me& cast = (me&) rhs;
        cast._handle = nullptr;
    }

    me::~dlib() { rel(); }

    me& me::operator=(const me& rhs) {
        WHEN(this == &rhs) .ret(*this);

        _path = rhs._path;
        me& cast = (me&) rhs;
        _handle = cast._handle;
        cast._handle = nullptr;
        return *this;
    }

    std::vector<std::string> me::makePaths(const std::string& name) {
        nbool isStd = name == "c" || name == "m";
#ifdef BY_BUILD_PLATFORM_IS_WINDOWS
        WHEN(isStd) .ret(std::vector<std::string>{"ucrtbase.dll"});
        return {name + ".dll", name};
#elif defined(BY_BUILD_PLATFORM_IS_MAC)
        WHEN(isStd) .ret(std::vector<std::string>{"/usr/lib/libSystem.B.dylib"});
        // the loader looks into '/usr/local/lib' of Homebrew before the system, but it doesn't know the one of
        // Apple silicon. the system can also abort the process, when it's asked for its 'libcrypto'.
        const std::string& framework = name + ".framework/" + name;
        return {"/opt/homebrew/lib/lib" + name + ".dylib", "lib" + name + ".dylib", framework,
            "/Library/Frameworks/" + framework, "/System/Library/Frameworks/" + framework, name};
#else
        // `libc.so` is a text file for the linker, not a library.
        WHEN(isStd) .ret(std::vector<std::string>{"lib" + name + ".so.6"});
        return {"lib" + name + ".so", name};
#endif
    }

    const std::string& me::getPath() const { return _path; }

    void me::setPath(const std::string& path) { _path = path; }

    namespace {

        std::string getErrMsg() {
#ifdef BY_BUILD_PLATFORM_IS_WINDOWS
            constexpr ncnt sz = 256;
            static nchar buffer[sz] = {
                0,
            };
            auto err = GetLastError();
            if(FormatMessageA(FORMAT_MESSAGE_FROM_SYSTEM, nullptr, err, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
                   buffer, sz, nullptr))
                return buffer;
            else return "failed get error msg from `GetLastError`";
#else
            const nchar* msg = dlerror();
            return msg ? msg : "unknown error of dynamic library";
#endif
        }

    } // namespace

    tmay<std::string> me::load() {
#ifdef BY_BUILD_PLATFORM_IS_WINDOWS
        _handle = LoadLibraryA(_path.c_str());
#else
        _handle = dlopen(_path.c_str(), RTLD_LAZY);
#endif
        WHEN(_handle) .ret(tmay<std::string>());

        rel();
        return tmay<std::string>(getErrMsg());
    }

    nbool me::isLoaded() const { return _handle; }

    void me::rel() {
        if(!_handle) return ::by ::__indep_when__ ::get().ret();
#ifdef BY_BUILD_PLATFORM_IS_WINDOWS
        FreeLibrary(_handle);
#else
        dlclose(_handle);
#endif
        _handle = nullptr;
    }

    tmayFunc<void*> me::_accessFunc(const nchar* name) {
        WHEN_NUL(_handle).ret(tmayFunc<void*>(std::string("library not loaded")));

        void* func = nullptr;
#ifdef BY_BUILD_PLATFORM_IS_WINDOWS
        func = GetProcAddress(_handle, name);
#else
        func = dlsym(_handle, name);
#endif
        WHEN(func) .ret(tmayFunc<void*>(func));

        return tmayFunc<void*>(getErrMsg());
    }
} // namespace by
