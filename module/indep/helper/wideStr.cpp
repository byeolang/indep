#include "indep/helper/wideStr.hpp"

namespace by {

    BY(DEF_ME(wideStr))

    namespace {
        constexpr nbool IS_UTF16 = sizeof(wchar_t) == 2;
        constexpr char32_t BROKEN = 0xFFFD;

        nbool _isSurrogate(char32_t code) { return 0xD800 <= code && code <= 0xDFFF; }

        /** @brief takes one character and moves @p n to the next one. */
        char32_t _decode(const std::string& it, size_t& n) {
            nuchar first = it[n++];
            WHEN(first < 0x80) .ret(first);

            nint tails = first >= 0xF0 ? 3 : first >= 0xE0 ? 2 : 1;
            WHEN(first < 0xC2 || first > 0xF4) .ret(BROKEN);

            char32_t ret = first & (0x3F >> tails);
            for(nint left = tails; left > 0; left--) {
                WHEN(n >= it.size() || ((nuchar) it[n] & 0xC0) != 0x80) .ret(BROKEN);
                ret = ret << 6 | ((nuchar) it[n++] & 0x3F);
            }

            // the same character can be written longer, which isn't allowed.
            const char32_t mins[] = {0, 0x80, 0x800, 0x10000};
            return ret < mins[tails] || ret > 0x10FFFF || _isSurrogate(ret) ? BROKEN : ret;
        }

        void _encode(char32_t code, std::string& to) {
            if(code < 0x80) to += (nchar) code;
            else if(code < 0x800) {
                to += (nchar) (0xC0 | code >> 6);
                to += (nchar) (0x80 | (code & 0x3F));
            } else if(code < 0x10000) {
                to += (nchar) (0xE0 | code >> 12);
                to += (nchar) (0x80 | (code >> 6 & 0x3F));
                to += (nchar) (0x80 | (code & 0x3F));
            } else {
                to += (nchar) (0xF0 | code >> 18);
                to += (nchar) (0x80 | (code >> 12 & 0x3F));
                to += (nchar) (0x80 | (code >> 6 & 0x3F));
                to += (nchar) (0x80 | (code & 0x3F));
            }
        }
    } // namespace

    std::wstring me::toWide(const std::string& utf8) {
        std::wstring ret;
        for(size_t n = 0; n < utf8.size();) {
            char32_t code = _decode(utf8, n);
            if(IS_UTF16 && code >= 0x10000) {
                code -= 0x10000;
                ret += (wchar_t) (0xD800 + (code >> 10));
                ret += (wchar_t) (0xDC00 + (code & 0x3FF));
            } else ret += (wchar_t) code;
        }
        return ret;
    }

    std::string me::toUtf8(const std::wstring& wide) {
        std::string ret;
        for(size_t n = 0; n < wide.size(); n++) {
            char32_t code = (char32_t) wide[n];
            if(IS_UTF16) {
                code &= 0xFFFF;
                char32_t next = n + 1 < wide.size() ? (char32_t) wide[n + 1] & 0xFFFF : 0;
                if(0xD800 <= code && code < 0xDC00 && 0xDC00 <= next && next <= 0xDFFF) {
                    code = 0x10000 + ((code - 0xD800) << 10) + (next - 0xDC00);
                    n++;
                }
            }
            _encode(_isSurrogate(code) || code > 0x10FFFF ? BROKEN : code, ret);
        }
        return ret;
    }
} // namespace by
