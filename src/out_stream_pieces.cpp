#include "out_stream.h"

#include "internal_value.h"
#include "recursion_guard.h"

#include <jinja2cpp/template.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <string_view>
#include <utility>

// The pieces of a render that writes each piece (RenderOptions::writeEachPiece). Apart from out_stream.cpp: in
// one file with the usual sink path, the compiler takes the gathering sink as the likely target of the host
// sink's virtual Write, and every sink write pays the check (RenderSink benchmarks)
namespace jinja2
{
inline namespace v2
{
// The piece a render that writes each piece (RenderOptions::writeEachPiece) has gathered so far, and the bytes of
// it charged to the render's memory budget. It is the stream's sink until the piece ends, so that a piece
// reaches the host's sink in one Write however long it is, as Jinja2's generate() yields it. The stream counts
// the bytes as written when they are gathered, as the limit on the output (Settings::Limits::maxOutputSize)
// and the offsets of the generation spans read the count
class OutStream::HeldPiece final
    : public OutputSink
    , public OutputSinkW
{
public:
    explicit HeldPiece(void* sink, bool* markupOut = nullptr)
        : m_sink(sink)
        , m_markupOut(markupOut)
    {
    }
    HeldPiece(const HeldPiece&) = delete;
    HeldPiece(HeldPiece&&) = delete;
    HeldPiece& operator=(const HeldPiece&) = delete;
    HeldPiece& operator=(HeldPiece&&) = delete;
    // Gives the budget back what a render that failed left gathered
    ~HeldPiece() { ReleaseRenderMemory(m_charged); }

    void Write(std::string_view text) override { Gather(text.data(), text.size()); }
    void Write(std::wstring_view text) override { Gather(text.data(), text.size() * sizeof(wchar_t)); }

    // The host's sink, OutputSink or OutputSinkW by the stream's character size
    [[nodiscard]] void* Sink() const { return m_sink; }
    // The gathered piece, which the held piece no longer holds or charges
    std::string Take()
    {
        ReleaseRenderMemory(std::exchange(m_charged, 0));
        return std::exchange(m_bytes, std::string());
    }
    [[nodiscard]] bool Empty() const { return m_bytes.empty(); }
    void Mark(bool markup) noexcept { m_markup = markup; }
    // Tells the host whether the piece it gets next is Markup, and forgets the mark for the piece after it
    void PublishMark() noexcept
    {
        if (m_markupOut)
        {
            *m_markupOut = m_markup;
        }
        m_markup = false;
    }
    [[nodiscard]] size_t Size() const noexcept { return m_bytes.size(); }
    // Drops the bytes past `bytes` (at most the size) and gives back what they were charged
    void Truncate(size_t bytes) noexcept
    {
        const auto dropped = static_cast<std::uint64_t>(m_bytes.size() - bytes);
        const auto released = std::min(dropped, m_charged);
        m_charged -= released;
        ReleaseRenderMemory(released);
        m_bytes.resize(bytes);
    }
    // Writes the gathered bytes to `sink`, OutputSink or OutputSinkW by `charSize`, and empties the piece, which
    // keeps its storage. What they were charged is given back first: a sink that gathers charges them again
    void WriteTo(void* sink, size_t charSize)
    {
        ReleaseRenderMemory(std::exchange(m_charged, 0));
        WriteBytes(sink, charSize, m_bytes);
        m_bytes.clear();
    }
    static void WriteBytes(void* sink, size_t charSize, const std::string& bytes)
    {
        if (charSize == 1)
        {
            static_cast<OutputSink*>(sink)->Write(bytes);
            return;
        }
        // Copied out of the byte string, whose buffer need not be aligned for wchar_t (libc++'s short string)
        std::wstring wide(bytes.size() / sizeof(wchar_t), L'\0');
        std::memcpy(wide.data(), bytes.data(), wide.size() * sizeof(wchar_t));
        static_cast<OutputSinkW*>(sink)->Write(wide);
    }

private:
    // Charged before the piece grows: a piece past the budget fails the render, the last one too
    void Gather(const void* ptr, size_t bytes)
    {
        if (RenderMemoryCounted())
        {
            ChargeRenderMemory(bytes);
            m_charged += bytes;
        }
        m_bytes.append(static_cast<const char*>(ptr), bytes);
    }

    void* m_sink;
    bool* m_markupOut;
    std::string m_bytes;
    std::uint64_t m_charged = 0;
    bool m_markup = false;
};

void OutStream::HeldPieceDelete::operator()(HeldPiece* held) const noexcept
{
    // NOLINTNEXTLINE(cppcoreguidelines-owning-memory): the deleter of the HeldPieceOwner, the only owner
    delete held;
}

OutStream::HeldPieceOwner OutStream::WriteEachPiece(bool* markupOut)
{
    m_eachPiece = true;
    // Only a sink gets pieces: a string target takes the output as it comes
    if (!m_sink)
    {
        return {};
    }
    HeldPieceOwner held(new HeldPiece(m_sink, markupOut));
    m_held = held.get();
    m_sink = m_charSize == 1 ? static_cast<void*>(static_cast<OutputSink*>(m_held)) : static_cast<void*>(static_cast<OutputSinkW*>(m_held));
    return held;
}

void OutStream::MarkPiece(bool markup) noexcept
{
    if (m_held && m_eachPiece)
    {
        m_held->Mark(markup);
    }
}

void OutStream::FlushStatement()
{
    Flush();
    if (m_held && !m_holding)
    {
        EndPiece(false);
    }
}

void OutStream::EndPieces()
{
    if (m_held)
    {
        EndPiece(false);
    }
}

void OutStream::FlushPiece()
{
    if (m_writer || m_holding)
    {
        return;
    }
    FlushBuffer();
    if ((m_hold & HoldSpilled) != 0)
    {
        DeliverSpill();
    }
    if (m_held)
    {
        EndPiece(true);
    }
}

// The piece gathered goes to the host's sink in one Write; an empty one only when `writeEmpty`. Counted when
// gathered
void OutStream::EndPiece(bool writeEmpty)
{
    if (m_held->Empty() && !writeEmpty)
    {
        m_held->Mark(false);
        return;
    }
    m_held->PublishMark();
    const std::string piece = m_held->Take();
    HeldPiece::WriteBytes(m_held->Sink(), m_charSize, piece);
}

size_t OutStream::SpillSize() const noexcept
{
    return m_spill ? m_spill->Size() : 0;
}

// What a sink stream would give its sink while a mark lives (docs/tasks/0499). Charged to the memory budget as a
// gathered piece is; the stream counts it as written
void OutStream::Spill(const void* ptr, size_t bytes)
{
    if (!m_spill)
    {
        // NOLINTNEXTLINE(cppcoreguidelines-owning-memory): handed to the HeldPieceOwner in the same statement
        m_spill.reset(new HeldPiece(nullptr));
    }
    m_spill->Write(std::string_view(static_cast<const char*>(ptr), bytes));
    m_hold |= HoldSpilled;
}

bool OutStream::HoldBack(const void* ptr, size_t bytes)
{
    if (m_hold >= HoldPerMark)
    {
        // Held output is bounded as a value is (MaxSequenceSize characters, or the render's lower maxSequenceSize):
        // past that it goes to the sink, what was held first, and the calls that live can no longer take theirs back
        // (they fail as before docs/tasks/0499)
        if (static_cast<std::uint64_t>(SpillSize() / m_charSize) + (bytes / m_charSize) > detail::t_renderLimits.maxSequenceSize)
        {
            ++m_spillOverflows;
            if (m_spill && !m_spill->Empty())
            {
                m_spill->WriteTo(m_sink, m_charSize);
            }
            m_hold &= ~HoldSpilled;
            return false;
        }
        Spill(ptr, bytes);
        m_sinkWritten += bytes / m_charSize;
        return true;
    }
    DeliverSpill();
    return false;
}

// Once no mark lives, what was spilled goes to the sink (the host's or the gathered piece), counted already
void OutStream::DeliverSpill()
{
    if (m_hold != HoldSpilled)
    {
        return;
    }
    if (!m_spill->Empty())
    {
        m_spill->WriteTo(m_sink, m_charSize);
    }
    m_hold = 0;
}

void OutStream::TruncateSpill(size_t bytes) noexcept
{
    if (m_spill)
    {
        m_spill->Truncate(bytes);
    }
}

} // namespace v2
} // namespace jinja2
