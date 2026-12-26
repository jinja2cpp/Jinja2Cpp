#ifndef JINJA2CPP_GENERIC_LIST_ITERATOR_H
#define JINJA2CPP_GENERIC_LIST_ITERATOR_H

#include "fwd.h" // IWYU pragma: export
#include "generic_list.h"
#include "value.h" // NOLINT(misc-header-include-cycle): value.h ends by including this header, so Value comes first either way
#include "value_ptr.h"

#include <jinja2cpp/config.h>

#include <cstddef>
#include <iterator>
#include <optional>
#include <utility>

JINJA2CPP_SUPPRESS_DLL_INTERFACE_WARNINGS_BEGIN

namespace jinja2
{
inline namespace v2
{
namespace detail
{
class JINJA2CPP_EXPORT GenericListIterator
{
public:
    using iterator_category = std::input_iterator_tag;
    using value_type = Value;
    using difference_type = std::ptrdiff_t;
    using reference = const Value&;
    using pointer = const Value*;
    using EnumeratorPtr = types::ValuePtr<IListEnumerator>;

    GenericListIterator() = default;

    explicit GenericListIterator(std::optional<ListEnumeratorPtr> enumerator)
        : m_enumerator{ std::move(enumerator) }
    {
        if (m_enumerator)
        {
            m_hasValue = (*m_enumerator)->MoveNext();
        }

        if (m_hasValue)
        {
            m_current = (*m_enumerator)->GetCurrent();
        }
        else
        {
            // An empty list starts at end(), as operator++ leaves an exhausted iterator
            m_enumerator.reset();
        }
    }

    bool operator==(const GenericListIterator& other) const
    {
        if (m_hasValue != other.m_hasValue)
        {
            return false;
        }
        if (!m_enumerator && !other.m_enumerator)
        {
            return true;
        }
        if (this->m_enumerator && other.m_enumerator && !(*m_enumerator)->IsEqual(*(*other.m_enumerator)))
        {
            return false;
        }
        if ((m_enumerator && !other.m_enumerator) || (!m_enumerator && other.m_enumerator))
        {
            return false;
        }
        if (m_current != other.m_current)
        {
            return false;
        }
        return true;
    }

    bool operator!=(const GenericListIterator& other) const
    {
        return !(*this == other);
    }

    reference operator*() const
    {
        return m_current;
    }

    pointer operator->() const
    {
        return &m_current;
    }

    GenericListIterator& operator++()
    {
        if (!m_enumerator)
        {
            return *this;
        }
        m_hasValue = (*m_enumerator)->MoveNext();
        if (m_hasValue)
        {
            m_current = (*m_enumerator)->GetCurrent();
        }
        else
        {
            Value tempVal;
            using std::swap;
            swap(m_current, tempVal);
            m_enumerator.reset();
        }

        return *this;
    }

    GenericListIterator operator++(int)
    {
        GenericListIterator result(std::move(m_current));

        this->operator++();
        return result;
    }
private:
    explicit GenericListIterator(Value&& val)
        : m_hasValue(true)
        , m_current(std::move(val))
    {
    }

    std::optional<EnumeratorPtr> m_enumerator;
    bool m_hasValue = false;
    Value m_current;
};

} // namespace detail
} // namespace v2
} // namespace jinja2

JINJA2CPP_SUPPRESS_DLL_INTERFACE_WARNINGS_END

#endif // JINJA2CPP_GENERIC_LIST_ITERATOR_H
