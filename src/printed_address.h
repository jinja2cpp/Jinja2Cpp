#ifndef JINJA2CPP_SRC_PRINTED_ADDRESS_H
#define JINJA2CPP_SRC_PRINTED_ADDRESS_H

#include <jinja2cpp/config.h>

namespace jinja2
{
inline namespace v2
{
// The address a repr prints for an object (`<function f at 0x...>`): the object's own, or one fixed address once a
// harness that compares two renders of a template turned stable addresses on, since a template can reduce an address
// to output that no `0x` check can spot, such as the set of its digits (docs/tasks/0641). Identity checks never read
// it; it only changes what a repr prints.
const void* PrintedAddress(const void* address) noexcept;

// For the fuzz targets that compare renders only; process-wide and never turned off again
JINJA2CPP_EXPORT void UseStableAddressesForTesting() noexcept;
} // namespace v2
} // namespace jinja2

#endif // JINJA2CPP_SRC_PRINTED_ADDRESS_H
