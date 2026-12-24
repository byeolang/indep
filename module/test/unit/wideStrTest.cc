#include "test/common/dep.hpp"

using namespace by;
using namespace std;

TEST(wideStrTest, restoresWhatItConverted) {
    const nchar* strs[] = {"", "abc", "\xC3\xA9", "\xEB\xB3\x84", "a\xF0\x9F\x8C\x9Fz"};
    for(const nchar* e: strs)
        ASSERT_EQ(wideStr::toUtf8(wideStr::toWide(e)), e);
}

TEST(wideStrTest, matchesLiteral) {
    ASSERT_EQ(wideStr::toWide("\xEB\xB3\x84"), L"\uBCC4");
    ASSERT_EQ(wideStr::toWide("\xF0\x9F\x8C\x9F"), L"\U0001F31F"); // a surrogate pair on windows.
}

TEST(wideStrTest, brokenBytesAreReplaced) {
    ASSERT_EQ(wideStr::toWide("a\xFFz"), L"a\uFFFDz");
    ASSERT_EQ(wideStr::toWide("\xEB\xB3"), L"\uFFFD");
    ASSERT_EQ(wideStr::toWide("\xC0\x80"), L"\uFFFD\uFFFD"); // longer than needed.
}

TEST(wideStrTest, loneSurrogateIsReplaced) {
    wstring lone(1, (wchar_t) 0xD800);
    ASSERT_EQ(wideStr::toUtf8(lone + L"z"), "\xEF\xBF\xBDz");
}
