#include "Platform/Win32/StringConvert.h"

#include <gtest/gtest.h>

namespace misli::win32 {
namespace {

TEST(StringConvert, EmptyStrings)
{
    EXPECT_EQ(ToWide(""), L"");
    EXPECT_EQ(ToUtf8(L""), "");
}

TEST(StringConvert, AsciiIsUnchanged)
{
    EXPECT_EQ(ToWide("Misli Engine"), L"Misli Engine");
    EXPECT_EQ(ToUtf8(L"Misli Engine"), "Misli Engine");
}

TEST(StringConvert, CroatianLettersRoundTrip)
{
    const std::string text = "Čćđšž ČĆĐŠŽ";
    EXPECT_EQ(ToWide(text), L"Čćđšž ČĆĐŠŽ");
    EXPECT_EQ(ToUtf8(ToWide(text)), text);
}

TEST(StringConvert, CharactersOutsideTheBmpUseSurrogatePairs)
{
    const std::string cozy = "\xF0\x9F\x8F\xA0"; // U+1F3E0 house
    const std::wstring wide = ToWide(cozy);
    ASSERT_EQ(wide.size(), 2u);
    EXPECT_EQ(ToUtf8(wide), cozy);
}

TEST(StringConvert, InvalidUtf8BecomesReplacementCharacter)
{
    std::string invalid = "ab";
    invalid.insert(1, 1, static_cast<char>(0xFF)); // 0xFF never appears in UTF-8
    EXPECT_EQ(ToWide(invalid), L"a�b");
}

TEST(StringConvert, EmbeddedNullsArePreserved)
{
    const std::string text("a\0b", 3);
    EXPECT_EQ(ToWide(text).size(), 3u);
}

} // namespace
} // namespace misli::win32
