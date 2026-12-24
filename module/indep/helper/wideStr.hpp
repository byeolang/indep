/// @file
#pragma once

#include "indep/common.hpp"
#include "indep/def.hpp"
#include "indep/macro.hpp"
#include <string>

namespace by {

    /** @ingroup indep
     *  @brief converts between UTF-8 and `wchar_t`, whose size depends on the platform
     *  @details broken bytes become U+FFFD.
     */
    class _nout wideStr {
        BY(ME(wideStr))

    public:
        static std::wstring toWide(const std::string& utf8);
        static std::string toUtf8(const std::wstring& wide);
    };
} // namespace by
