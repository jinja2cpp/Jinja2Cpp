#include "out_stream.h"

#include "contracts.h"
#include "internal_value.h"
#include "recursion_guard.h"
#include "value_visitors.h"

#include <jinja2cpp/template.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>

namespace jinja2
{
inline namespace v2
{
void OutStream::Flush()
{
    // An inner string flushes through FlushInner, which checks its growth: the render's own output pays no test
    // here (docs/tasks/0652)
    JINJA2CPP_ASSERT(!m_inner);
    if (!m_writer)
    {
        // What a mark spilled goes to the sink too, before the buffer that came after it: a sink write delivers it
        // first, so only an empty buffer needs the test
        if (m_cur != m_buffer)
        {
            AppendToOuter(m_buffer, static_cast<size_t>(m_cur - m_buffer));
            m_cur = m_buffer;
        }
        else if ((m_hold & HoldSpilled) != 0)
        {
            DeliverSpill();
        }
    }
}

bool OutStream::RollbackTo(const Mark& mark)
{
    if (m_writer)
    {
        return false;
    }
    if (m_sink)
    {
        // The held output outgrew its cap and reached the sink since the mark: it cannot be taken back
        if (m_spillOverflows != mark.m_overflows)
        {
            return false;
        }
        // Nothing left the buffer since: it still holds what it held, up to the mark
        if (m_sinkWritten == mark.m_base)
        {
            m_cur = mark.m_cur;
            return true;
        }
        // Everything that left it went to the spill while the mark lived, the buffer first and whole: its part before
        // the mark follows what the spill held at the mark, and the buffer starts anew
        const auto kept = static_cast<size_t>(mark.m_cur - m_buffer);
        TruncateSpill(mark.m_spill + kept);
        m_sinkWritten = mark.m_base + (kept / m_charSize);
        m_cur = m_buffer;
        return true;
    }
    // The buffer was appended to the target whole (FlushBuffer, WriteLong) if the target grew since the mark: its
    // part before the mark is then at the end of what the target held, and the buffer starts anew
    const size_t size = TargetSize();
    if (size == mark.m_base)
    {
        m_cur = mark.m_cur;
        return true;
    }
    const size_t kept = static_cast<size_t>(mark.m_cur - m_buffer) / m_charSize;
    if (m_charSize == 1)
    {
        static_cast<std::string*>(m_target)->resize(mark.m_base + kept);
    }
    else
    {
        static_cast<std::wstring*>(m_target)->resize(mark.m_base + kept);
    }
    m_cur = m_buffer;
    return true;
}

void OutStream::FlushBuffer()
{
    if (m_cur != m_buffer)
    {
        AppendToTarget(m_buffer, static_cast<size_t>(m_cur - m_buffer));
        m_cur = m_buffer;
    }
}

void OutStream::FlushInner()
{
    if (m_cur != m_buffer)
    {
        AppendToInner(m_buffer, static_cast<size_t>(m_cur - m_buffer));
        m_cur = m_buffer;
    }
}

void OutStream::AppendToTarget(const void* ptr, size_t bytes)
{
    if (m_sink)
    {
        WriteToSink(ptr, bytes);
        return;
    }
    if (m_inner)
    {
        AppendToInner(ptr, bytes);
        return;
    }
    AppendToString(ptr, bytes);
}

inline void OutStream::AppendToOuter(const void* ptr, size_t bytes)
{
    if (m_sink)
    {
        WriteToSink(ptr, bytes);
        return;
    }
    AppendToString(ptr, bytes);
}

inline void OutStream::AppendToString(const void* ptr, size_t bytes)
{
    // Each append ends the path, so it keeps no state live past the call (docs/tasks/0652)
    if (m_charSize == 1)
    {
        static_cast<std::string*>(m_target)->append(static_cast<const char*>(ptr), bytes);
        return;
    }
    static_cast<std::wstring*>(m_target)->append(static_cast<const wchar_t*>(ptr), bytes / sizeof(wchar_t));
}

JINJA2CPP_NOINLINE void OutStream::AppendToInner(const void* ptr, size_t bytes)
{
    if (m_charSize == 1)
    {
        static_cast<std::string*>(m_target)->append(static_cast<const char*>(ptr), bytes);
    }
    else
    {
        static_cast<std::wstring*>(m_target)->append(static_cast<const wchar_t*>(ptr), bytes / sizeof(wchar_t));
    }
    NoteInnerGrowth();
}

void OutStream::NoteInnerGrowth()
{
    // Checked after the append, as the render's output is: the string passes the limit by one buffer or fragment at
    // most, each bounded itself
    const size_t size = TargetSize();
    if (size > detail::t_renderLimits.maxSequenceSize)
    {
        ThrowSequenceTooLong(size, "a rendered string");
    }
    if (!RenderMemoryCounted())
    {
        return;
    }
    const size_t capacity = m_charSize == 1 ? static_cast<const std::string*>(m_target)->capacity() : static_cast<const std::wstring*>(m_target)->capacity();
    const std::uint64_t bytes = std::uint64_t{ capacity } * m_charSize;
    if (bytes > m_charged)
    {
        ChargeRenderMemory(bytes - m_charged);
        m_charged = bytes;
    }
}

void OutStream::ReleaseCharged() noexcept
{
    ReleaseRenderMemory(std::exchange(m_charged, 0));
}

inline void OutStream::WriteToSink(const void* ptr, size_t bytes)
{
    // A sink is never given an empty chunk
    if (bytes == 0)
    {
        return;
    }
    // While a mark lives the sink gets nothing; once the last is gone, what it spilled comes first
    if (m_hold != 0 && HoldBack(ptr, bytes))
    {
        return;
    }
    const size_t length = bytes / m_charSize;
    if (m_charSize == 1)
    {
        static_cast<OutputSink*>(m_sink)->Write(std::string_view(static_cast<const char*>(ptr), length));
    }
    else
    {
        static_cast<OutputSinkW*>(m_sink)->Write(std::wstring_view(static_cast<const wchar_t*>(ptr), length));
    }
    m_sinkWritten += length;
}

void OutStream::WriteBufferSlow(const void* ptr, size_t length)
{
    if (m_writer)
    {
        m_writer->WriteBuffer(ptr, length);
        return;
    }
    if (length < BufferLength)
    {
        FlushBuffer();
        CopyToBuffer(ptr, length * m_charSize);
        return;
    }
    WriteLong(ptr, length);
}

void OutStream::WriteLong(const void* ptr, size_t length)
{
    // Writer and sink streams have no target string: testing m_target, as m_writer was tested
    // before sinks came, keeps the string's path one test long
    if (!m_target)
    {
        if (m_writer)
        {
            m_writer->WriteBuffer(ptr, length);
            return;
        }
        FlushBuffer();
        WriteToSink(ptr, length * m_charSize);
        return;
    }
    // An inner string checks each growth (InnerString): it takes AppendToTarget's path, so the narrow string's path
    // ends in its append and keeps no state live past it (docs/tasks/0652)
    if (m_charSize == 1 && !m_inner)
    {
        auto& str = *static_cast<std::string*>(m_target);
        if (m_cur != m_buffer)
        {
            // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): the buffer holds bytes (unsigned char) that are chars of the target string
            str.append(reinterpret_cast<const char*>(m_buffer), static_cast<size_t>(m_cur - m_buffer));
            m_cur = m_buffer;
        }
        str.append(static_cast<const char*>(ptr), length);
        return;
    }
    FlushBuffer();
    AppendToTarget(ptr, length * m_charSize);
}

void OutStream::WriteAscii(const char* str, size_t length)
{
    if (m_charSize == 1)
    {
        WriteBuffer(str, length);
        return;
    }
    // Numbers and names only: always shorter than the buffer
    if (length * sizeof(wchar_t) > static_cast<size_t>(m_end - m_cur))
    {
        FlushBuffer();
    }
    for (size_t idx = 0; idx != length; ++idx)
    {
        const auto ch = static_cast<wchar_t>(static_cast<unsigned char>(str[idx]));
        std::memcpy(m_cur, &ch, sizeof(ch));
        m_cur += sizeof(ch);
    }
}

void OutStream::WriteBool(bool value)
{
    if (value)
    {
        WriteAscii("True", 4);
    }
    else
    {
        WriteAscii("False", 5);
    }
}

template<typename CharT>
void OutStream::WriteInt(int64_t value)
{
    static constexpr char pairs[] = "00010203040506070809101112131415161718192021222324252627282930313233343536373839"
                                    "40414243444546474849505152535455565758596061626364656667686970717273747576777879"
                                    "8081828384858687888990919293949596979899";
    // A sign and up to 19 digits
    constexpr size_t maxLength = 20;
    if (static_cast<size_t>(m_end - m_cur) < maxLength * sizeof(CharT))
    {
        FlushBuffer();
    }

    auto digits = value < 0 ? 0 - static_cast<uint64_t>(value) : static_cast<uint64_t>(value);
    size_t length = value < 0 ? 2 : 1;
    for (auto rest = digits; rest >= 10; rest /= 10)
    {
        ++length;
    }
    // The number goes straight into the buffer, written from the end two digits at a time.
    // A wide character is stored through memcpy: the buffer holds bytes
    const auto put = [](unsigned char* at, char ch) {
        const auto wch = static_cast<CharT>(ch);
        std::memcpy(at, &wch, sizeof(CharT));
    };
    // The analyzer does not tie the digits written below to `length` counted above
    // NOLINTBEGIN(clang-analyzer-security.ArrayBound)
    // Offsets are in bytes: `start` points at unsigned char
    constexpr size_t width = sizeof(CharT);
    unsigned char* const start = m_cur;
    size_t pos = length * width;
    while (digits >= 100)
    {
        const auto idx = static_cast<size_t>(digits % 100) * 2;
        digits /= 100;
        pos -= 2 * width;
        put(start + pos, pairs[idx]);
        put(start + pos + width, pairs[idx + 1]);
    }
    if (digits >= 10)
    {
        const auto idx = static_cast<size_t>(digits) * 2;
        put(start + pos - (2 * width), pairs[idx]);
        put(start + pos - width, pairs[idx + 1]);
    }
    else
    {
        put(start + pos - width, static_cast<char>('0' + digits));
    }
    if (value < 0)
    {
        put(start, '-');
    }
    // NOLINTEND(clang-analyzer-security.ArrayBound)
    m_cur += length * sizeof(CharT);
}

namespace
{
#ifdef _MSC_VER
#define JINJA2CPP_NOINLINE __declspec(noinline)
#else
#define JINJA2CPP_NOINLINE __attribute__((noinline))
#endif

// Any other value, as ValueRenderer prints it. Kept out of line: its frame would slow
// down the common values
template<typename CharT>
JINJA2CPP_NOINLINE void RenderValue(const InternalValue& val, std::basic_string<CharT>& target)
{
    Apply<visitors::ValueRenderer<CharT>>(val, target);
}

// The index of alternative T in variant V
template<typename T, typename V>
struct IndexOfImpl;
template<typename T, typename... Alts>
struct IndexOfImpl<T, std::variant<Alts...>>
{
    static constexpr size_t Find()
    {
        constexpr bool matches[] = { std::is_same_v<T, Alts>... };
        size_t idx = 0;
        while (!matches[idx])
        {
            ++idx;
        }
        return idx;
    }
};
template<typename T, typename V>
constexpr size_t IndexOf = IndexOfImpl<T, V>::Find();
} // namespace

template<typename CharT>
void OutStream::WriteValueTo(const InternalValue& val)
{
    using string_t = std::basic_string<CharT>;
    using view_t = std::basic_string_view<CharT>;
    // The values a template prints most, written as ValueRenderer writes them. A test per
    // kind, most frequent first, costs less than a dispatch on the kind; strings meet at
    // one WriteString, which then stays inline
    if (const auto* num = GetIf<int64_t>(&val))
    {
        WriteInt<CharT>(*num);
        return;
    }
    auto text = AsStringView<CharT>(val);
    if (!text)
    {
        if (const auto* ref = GetIf<ValueRef>(&val))
        {
            const auto& refData = ref->get().GetData();
            using RefData = std::decay_t<decltype(refData)>;
            switch (refData.index())
            {
            case IndexOf<int64_t, RefData>:
                WriteInt<CharT>(*std::get_if<int64_t>(&refData));
                return;
            case IndexOf<string_t, RefData>:
                text = view_t(*std::get_if<string_t>(&refData));
                break;
            case IndexOf<view_t, RefData>:
                text = *std::get_if<view_t>(&refData);
                break;
            case IndexOf<bool, RefData>:
                WriteBool(*std::get_if<bool>(&refData));
                return;
            default:
                break;
            }
        }
        else if (const auto* flag = GetIf<bool>(&val))
        {
            WriteBool(*flag);
            return;
        }
    }
    if (text)
    {
        WriteString(*text);
        return;
    }

    WriteRendered<CharT>(val);
}

// The values WriteValueTo has no fast path for. Out of line, so that its fast paths keep their frame: a string
// target's checks (InnerString) or a sink's string would make them save more registers (docs/tasks/0652)
template<typename CharT>
JINJA2CPP_NOINLINE void OutStream::WriteRendered(const InternalValue& val)
{
    if (m_sink)
    {
        // Through the buffer: such values are mostly short (a float, None), and each would otherwise be a chunk of
        // its own
        std::basic_string<CharT> rendered;
        RenderValue(val, rendered);
        WriteBuffer(rendered.data(), rendered.size());
        return;
    }
    FlushBuffer();
    RenderValue(val, *static_cast<std::basic_string<CharT>*>(m_target));
    if (m_inner)
    {
        NoteInnerGrowth();
    }
}

template void OutStream::WriteValueTo<char>(const InternalValue& val);
template void OutStream::WriteValueTo<wchar_t>(const InternalValue& val);
} // namespace v2
} // namespace jinja2
