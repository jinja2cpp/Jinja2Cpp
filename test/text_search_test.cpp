#include "../src/recursion_guard.h"
#include "../src/text_search.h"

#include <jinja2cpp/template_env.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <iterator>
#include <random>
#include <string>
#include <string_view>
#include <thread>

using namespace jinja2;

namespace
{
template<typename CharT>
std::basic_string<CharT> Repeat(std::basic_string_view<CharT> text, std::size_t size)
{
    std::basic_string<CharT> result;
    while (result.size() < size)
    {
        result += text.substr(0, size - result.size());
    }
    return result;
}

template<typename CharT>
class TextSearchTest : public ::testing::Test
{
public:
    using Text = std::basic_string<CharT>;
    using TextView = std::basic_string_view<CharT>;

    // Characters of the first `letters` of the alphabet: few of them make long partial matches
    Text RandomText(std::size_t size, int letters)
    {
        Text result;
        for (std::size_t idx = 0; idx < size; ++idx)
        {
            result.push_back(static_cast<CharT>('a' + Random(static_cast<std::size_t>(letters) - 1)));
        }
        return result;
    }
    std::size_t Random(std::size_t max) { return std::uniform_int_distribution<std::size_t>(0, max)(m_random); }

    // The standard searches are the reference, for short texts
    static void Check(TextView text, TextView sub, std::size_t pos)
    {
        const auto narrow = [](TextView view) {
            std::string result;
            std::transform(view.begin(), view.end(), std::back_inserter(result), [](CharT ch) { return static_cast<char>(ch); });
            return result;
        };
        const auto describe = [&] { return "text " + narrow(text) + "\nsub " + narrow(sub) + "\npos " + std::to_string(pos); };
        ASSERT_EQ(text.find(sub, pos), FindText<CharT>(text, sub, pos)) << describe();
        ASSERT_EQ(text.rfind(sub), RfindText<CharT>(text, sub)) << describe();
        // FindText asks for it only once a search goes badly
        if (!sub.empty())
        {
            ASSERT_EQ(text.find(sub, pos), detail::FindTwoWay(text, sub, pos)) << describe();
        }
    }

private:
    std::mt19937 m_random{ 731 }; // NOLINT(bugprone-random-generator-seed): a fixed sample, the same in every run
};

using CharTypes = ::testing::Types<char, wchar_t>;
// The empty argument: Clang's -Wpedantic refuses a macro without its variadic one
TYPED_TEST_SUITE(TextSearchTest, CharTypes, );
} // namespace

// Random needles, most of them taken from the text and some changed in one place, around the length where the search
// changes its method; periodic texts, which make the most of the partial matches
TYPED_TEST(TextSearchTest, FindsWhatTheStandardSearchFinds)
{
    using String = typename TestFixture::Text;
    using View = typename TestFixture::TextView;
    for (int round = 0; round < 20000; ++round)
    {
        const int letters = round % 3 == 0 ? 3 : 2;
        const bool isPeriodic = round % 2 == 0;
        const auto unit = this->RandomText(1 + this->Random(isPeriodic ? 40 : 0), letters);
        const auto text = (isPeriodic ? Repeat<TypeParam>(unit, this->Random(300)) : this->RandomText(this->Random(300), letters)) + this->RandomText(this->Random(40), letters);
        const auto from = this->Random(text.size());
        auto sub = String(View(text).substr(from, this->Random(120)));
        if (round % 5 == 0 && !sub.empty())
        {
            sub[this->Random(sub.size() - 1)] = static_cast<TypeParam>('a' + this->Random(2));
        }
        if (round % 7 == 0)
        {
            sub = Repeat<TypeParam>(unit, 1 + this->Random(120));
        }
        this->Check(text, sub, round % 4 == 0 ? this->Random(text.size() + 1) : 0);
        if (this->HasFatalFailure())
        {
            return;
        }
    }
}

// The two-way search on every needle of up to 9 characters in every text of 11 of two letters
TYPED_TEST(TextSearchTest, TwoWaySearchFindsEveryShortNeedle)
{
    using String = typename TestFixture::Text;
    const auto word = [](unsigned bits, std::size_t size) {
        String result;
        for (std::size_t idx = 0; idx < size; ++idx)
        {
            result.push_back(static_cast<TypeParam>('a' + ((bits >> idx) & 1U)));
        }
        return result;
    };
    constexpr std::size_t textSize = 11;
    for (unsigned textBits = 0; textBits < (1U << textSize); ++textBits)
    {
        const auto text = word(textBits, textSize);
        for (std::size_t size = 1; size < 10; size += 2)
        {
            // Every needle of the size against some of the texts, so that all pairs of a needle and a match come up
            for (unsigned bits = textBits % 7; bits < (1U << size); bits += 7)
            {
                this->Check(text, word(bits, size), 0);
                if (this->HasFatalFailure())
                {
                    return;
                }
            }
        }
    }
}

TYPED_TEST(TextSearchTest, FindsAtTheEnds)
{
    using String = typename TestFixture::Text;
    const String text(200, TypeParam('a'));
    const auto needle = String(100, TypeParam('a'));
    const auto last = text + TypeParam('b');
    const auto first = TypeParam('b') + text;
    EXPECT_EQ(100U, FindText<TypeParam>(last, needle + TypeParam('b')));
    EXPECT_EQ(0U, RfindText<TypeParam>(first, TypeParam('b') + needle));
    EXPECT_EQ(String::npos, FindText<TypeParam>(text, needle + TypeParam('b')));
    EXPECT_EQ(String::npos, RfindText<TypeParam>(text, TypeParam('b') + needle));
    EXPECT_EQ(String::npos, FindText<TypeParam>(needle, text));
    EXPECT_EQ(String::npos, RfindText<TypeParam>(needle, text));
    EXPECT_EQ(200U, FindText<TypeParam>(text, String(), 200));
    EXPECT_EQ(String::npos, FindText<TypeParam>(text, needle, 201));
}

// The shared library does not export RenderLimitsScope
#ifndef JINJA2CPP_LINK_AS_SHARED
// A deadline stops a search inside it, and a loop of short ones between them (docs/tasks/0282): the render's end, where
// a deadline is checked too, would hide a search that never looks at the clock
TYPED_TEST(TextSearchTest, StopsAtADeadline)
{
    using String = typename TestFixture::Text;
    using View = typename TestFixture::TextView;
    constexpr auto a = TypeParam('a');
    constexpr auto b = TypeParam('b');
    const String text(200000, a);
    const auto shortNeedle = String(9, a) + b;
    const auto longNeedle = String(50000, a) + b;
    const auto longFromEnd = b + String(50000, a);
    String accents;
    for (int i = 0; i < 50000; ++i)
    {
        accents += sizeof(TypeParam) == 1 ? String{ static_cast<TypeParam>(0xC3), static_cast<TypeParam>(0xA9) } : String{ static_cast<TypeParam>(0xE9) };
    }

    Settings::Limits limits;
    limits.maxRenderTime = std::chrono::milliseconds(1);
    const RenderLimitsScope scope(&limits, nullptr);
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
    EXPECT_ANY_THROW(FindText<TypeParam>(text, shortNeedle));
    EXPECT_ANY_THROW(FindText<TypeParam>(text, longNeedle));
    EXPECT_ANY_THROW(detail::FindTwoWay(View(text), View(longNeedle), 0));
    EXPECT_ANY_THROW(RfindText<TypeParam>(text, b + String(9, a)));
    EXPECT_ANY_THROW(RfindText<TypeParam>(text, longFromEnd));
    EXPECT_ANY_THROW(CharSet<TypeParam>{ View(accents) });
    const String one(1, a);
    EXPECT_ANY_THROW({
        for (std::size_t pos = 0; pos != View::npos; ++pos)
        {
            pos = FindText<TypeParam>(text, one, pos);
        }
    });
    EXPECT_ANY_THROW({
        for (auto rest = View(text); !rest.empty();)
        {
            rest = rest.substr(0, RfindText<TypeParam>(rest, one));
        }
    });
}

// The searches of a text with a deadline run in slices of 2^16 positions: matches before, across and after their ends
TYPED_TEST(TextSearchTest, FindsAcrossSlices)
{
    using String = typename TestFixture::Text;
    Settings::Limits limits;
    limits.maxRenderTime = std::chrono::hours(1);
    const RenderLimitsScope scope(&limits, nullptr);
    constexpr std::size_t slice = 1U << 16;
    for (const std::size_t size : { 1U, 2U, 31U, 32U, 33U, 100U })
    {
        const auto sub = String(size - 1, TypeParam('a')) + TypeParam('b');
        for (const auto at : { slice - size, slice - 1, slice, slice + 1, (2 * slice) - 1, 2 * slice })
        {
            const auto text = String(at, TypeParam('a')) + sub;
            EXPECT_EQ(at, FindText<TypeParam>(text, sub)) << size;
            EXPECT_EQ(at, RfindText<TypeParam>(text, sub)) << size;
            EXPECT_EQ(String::npos, FindText<TypeParam>(text, sub, at + 1)) << size;
            EXPECT_EQ(String::npos, FindText<TypeParam>(text, sub, text.size() + 1)) << size;
        }
    }
}

#endif // JINJA2CPP_LINK_AS_SHARED

// One look for a character of the set, whatever its size: ASCII and others, one that is part of another's bytes
TEST(CharSetTest, HoldsTheCharactersOfItsText)
{
    const std::string chars = "a\xC3\xA9z\xE4\xB8\xAD";
    const CharSet<char> set{ std::string_view(chars) };
    EXPECT_TRUE(set.Contains("a"));
    EXPECT_TRUE(set.Contains("z"));
    EXPECT_TRUE(set.Contains("\xC3\xA9"));
    EXPECT_TRUE(set.Contains("\xE4\xB8\xAD"));
    EXPECT_FALSE(set.Contains("b"));
    EXPECT_FALSE(set.Contains("\xC3"));
    EXPECT_FALSE(set.Contains("\xA9"));
    EXPECT_FALSE(set.Contains("\xC3\xA8"));
    EXPECT_FALSE(CharSet<char>(std::string_view()).Contains("a"));
    const CharSet<wchar_t> wide{ std::wstring_view(L"a\u00E9") };
    EXPECT_TRUE(wide.Contains(L"\u00E9"));
    EXPECT_FALSE(wide.Contains(L"\u00E8"));
}
