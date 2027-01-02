#include "decimal_number.h"

#include <fast_float/fast_float.h> // IWYU pragma: keep (declares from_chars with its default template arguments)
#include <fast_float/float_common.h>
#include <fast_float/parse_number.h>

#include "fmt_include.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>

namespace jinja2
{
inline namespace v2
{

std::optional<double> ParseDecimal(std::string_view text)
{
    const char* const begin = text.data();
    const char* const end = begin + text.size();
    double result = 0;
    // fast_float rounds correctly and sets inf or 0 when it reports the value out of range
    // The analyzer reports these inside fast_float: its flag enum combined with operator|
    // and its power-of-five table indexed by a range-checked exponent
    // NOLINTBEGIN(clang-analyzer-security.ArrayBound,clang-analyzer-optin.core.EnumCastOutOfRange)
    const auto parsed = fast_float::from_chars(begin, end, result,
                                               fast_float::chars_format::general | fast_float::chars_format::allow_leading_plus | fast_float::chars_format::no_infnan);
    // NOLINTEND(clang-analyzer-security.ArrayBound,clang-analyzer-optin.core.EnumCastOutOfRange)
    if (parsed.ptr != end || (parsed.ec != std::errc() && parsed.ec != std::errc::result_out_of_range))
    {
        return std::nullopt;
    }
    return result;
}

// The analyzer follows ParseDecimal into fast_float from every path here and reports what it
// reports there: the flag enum combined with operator| and the range-checked table index
// NOLINTBEGIN(clang-analyzer-security.ArrayBound,clang-analyzer-optin.core.EnumCastOutOfRange)
double FloatAsDecimalDouble(float val)
{
    const auto widened = static_cast<double>(val);
    if (!std::isfinite(val))
    {
        return widened;
    }
    // A float's longest decimal, "-1.17549435e-38", is 15 characters
    char buffer[32];
    auto nearest = [&buffer, val](const char* end) -> std::optional<double> {
        const auto decimal = ParseDecimal(std::string_view(buffer, static_cast<size_t>(end - buffer)));
        return decimal && static_cast<float>(*decimal) == val ? decimal : std::nullopt;
    };
    if (auto decimal = nearest(fmt::format_to(buffer, "{}", val)))
    {
        return *decimal;
    }
    // The double nearest the shortest decimal can round to the neighbouring float: 2 of all
    // 2^32, +-7.038531e-26, checked exhaustively. One more digit, 7.0385307e-26, round-trips
    for (int precision = 7; precision <= 8; ++precision)
    {
        if (auto decimal = nearest(fmt::format_to(buffer, "{:.{}e}", val, precision)))
        {
            return *decimal;
        }
    }
    return widened;
}
// NOLINTEND(clang-analyzer-security.ArrayBound,clang-analyzer-optin.core.EnumCastOutOfRange)

std::string FormatLongPrecision(double magnitude, char type, int64_t precision, bool alternate)
{
    // A double has at most 1074 digits after the decimal point and 767 significant ones, so that it is exact here
    // and only zeros follow
    constexpr int64_t maxFraction = 1074;
    constexpr int64_t maxSignificant = 767;
    const bool isFixed = type == 'f' || type == 'F';
    const bool isGeneral = type == 'g' || type == 'G';
    const auto exact = static_cast<int>(std::min(precision, isFixed ? maxFraction : maxSignificant));
    const char format[] = { '{', ':', alternate ? '#' : '-', '.', '{', '}', type, '}' };
    auto result = fmt::format(fmt::runtime(std::string_view(format, sizeof(format))), magnitude, exact);
    // %g drops the trailing zeros unless '#' keeps them
    if (isGeneral && !alternate)
    {
        return result;
    }
    // 'f' may be a zero short already, so its zeros are counted from what is there
    const auto present = isFixed ? static_cast<int64_t>(result.size() - result.find('.') - 1) : int64_t{ exact };
    const auto zeros = static_cast<size_t>(precision - present);
    result.insert(isFixed ? result.size() : std::min(result.find_first_of("eE"), result.size()), zeros, '0');
    return result;
}

} // namespace v2
} // namespace jinja2
