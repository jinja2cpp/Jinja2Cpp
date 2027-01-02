#ifndef JINJA2CPP_SRC_DECIMAL_NUMBER_H
#define JINJA2CPP_SRC_DECIMAL_NUMBER_H

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace jinja2
{
inline namespace v2
{

// The double nearest the decimal number that is all of `text`: an optional sign, digits with
// an optional '.' ("1.5", ".5", "5.") and an optional exponent, '.' being the decimal point
// whatever the C locale (docs/tasks/0333). An exponent out of range gives inf or 0, as
// Python's float() does. nullopt for anything else: whitespace, inf/nan, hex, a bare sign
std::optional<double> ParseDecimal(std::string_view text);

// The double a float is in a template: the one nearest the float's shortest round-trip decimal,
// so 12.123f is 12.123, as Python and numpy print it (docs/tasks/0039). Converting it back to
// float gives `val` exactly; inf, nan and -0.0 stay as they are
double FloatAsDecimalDouble(float val);

// The longest precision that fmt formats right for every double. Past 767 significant digits, where a double is
// exact, its 'f' and 'g' leave out a zero: "{:.800f}" of 1.0 has 799 zeros (fmt 12.2.1, docs/tasks/0752). The
// largest double has 309 digits before the decimal point
constexpr int64_t MaxFmtPrecision = 450;

// `magnitude`, finite and not negative, as C's printf writes it with a precision above MaxFmtPrecision. `type` is
// one of e, E, f, F, g and G; `alternate` is the '#' flag. The caller checks the size against the limits
std::string FormatLongPrecision(double magnitude, char type, int64_t precision, bool alternate);

} // namespace v2
} // namespace jinja2

#endif // JINJA2CPP_SRC_DECIMAL_NUMBER_H
