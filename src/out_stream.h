#ifndef JINJA2CPP_SRC_OUT_STREAM_H
#define JINJA2CPP_SRC_OUT_STREAM_H

#include "internal_value.h"
#include "contracts.h"

#include <jinja2cpp/fwd.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <memory>
#include <string>
#include <utility>

namespace jinja2
{
inline namespace v2
{
// Where a render writes its output. A render to a string, the common case, gathers the
// output in a small buffer and appends it to the string a buffer at a time: a fragment
// costs a bounds check and a memcpy, with no virtual call (docs/tasks/0113). A render to a
// host's sink (RenderTo) gathers it the same way and writes it to the sink a buffer at a
// time. Any other target goes through a StreamWriter.
class OutStream
{
public:
    struct StreamWriter
    {
        virtual ~StreamWriter() = default;

        virtual void WriteBuffer(const void* ptr, size_t length) = 0;
        virtual void WriteValue(const InternalValue& val) = 0;
    };

    // The buffer is left uninitialised: only its written part is ever read
    // NOLINTBEGIN(cppcoreguidelines-pro-type-member-init)
    // Writes through a writer that outlives the stream. `sink` is the sink of the stream the
    // writer writes on to, if any: a writer stream only keeps it for ReachesSink
    explicit OutStream(StreamWriter* writer, void* sink = nullptr)
        : m_writer(writer)
        , m_sink(sink)
        , m_end(m_buffer)
    {}
    // Appends to `target`, which must outlive the stream. The output reaches the string
    // only when the stream is flushed: a render that throws leaves the rest unwritten.
    explicit OutStream(std::string& target)
        : m_target(&target)
    {}
    explicit OutStream(std::wstring& target)
        : m_target(&target)
        , m_charSize(sizeof(wchar_t))
        , m_end(m_buffer + sizeof(m_buffer))
    {}
    // A string a render makes inside itself (a macro or call result, a block capture, a filter block, an imported
    // module's body): RenderToString. Its target grows past no maxSequenceSize and counts against the render's memory
    // budget while the stream lives, as a string value does (docs/tasks/0647). Every write to the target checks it:
    // AppendToTarget, WriteLong and WriteValueTo's RenderValue. The render's own output string has maxOutputSize
    struct InnerString
    {
    };
    OutStream(std::string& target, InnerString /*tag*/)
        : OutStream(target)
    {
        m_inner = true;
    }
    OutStream(std::wstring& target, InnerString /*tag*/)
        : OutStream(target)
    {
        m_inner = true;
    }
    // Writes to `sink`, which must outlive the stream, as a string target is appended to:
    // what is written before a render throws stays written
    explicit OutStream(OutputSink& sink)
        : m_sink(&sink)
    {}
    explicit OutStream(OutputSinkW& sink)
        : m_sink(&sink)
        , m_charSize(sizeof(wchar_t))
        , m_end(std::end(m_buffer))
    {}
    // NOLINTEND(cppcoreguidelines-pro-type-member-init)

    // A stream refers to its own buffer, so it stays where it was made (return it as a prvalue)
    OutStream(const OutStream&) = delete;
    OutStream(OutStream&&) = delete;
    OutStream& operator=(const OutStream&) = delete;
    OutStream& operator=(OutStream&&) = delete;
    // An inner string's charge is released by the InnerCharge guard that RenderToString keeps beside the stream, so
    // the render's own stream pays no test here (docs/tasks/0652)
    ~OutStream() { JINJA2CPP_ASSERT_NOEXCEPT(m_charged == 0); }

    // Releases what an inner string stream charged to the render's memory budget when the scope ends, the stream's
    // or the render's exception (InnerString). RenderToString, the only maker of inner streams, keeps one
    class InnerCharge
    {
    public:
        explicit InnerCharge(OutStream& stream) noexcept
            : m_stream(stream)
        {
        }
        InnerCharge(const InnerCharge&) = delete;
        InnerCharge(InnerCharge&&) = delete;
        InnerCharge& operator=(const InnerCharge&) = delete;
        InnerCharge& operator=(InnerCharge&&) = delete;
        ~InnerCharge()
        {
            if (m_stream.m_charged != 0)
            {
                m_stream.ReleaseCharged();
            }
        }

    private:
        OutStream& m_stream;
    };

    // `length` counts characters of the target's type
    void WriteBuffer(const void* ptr, size_t length)
    {
        const size_t bytes = length * m_charSize;
        if (bytes <= static_cast<size_t>(m_end - m_cur))
        {
            CopyToBuffer(ptr, bytes);
            return;
        }
        WriteBufferSlow(ptr, length);
    }

    // A fragment this long skips the buffer: copying it there would only add a copy
    static constexpr size_t LongLength = 128;
    // Writes a fragment of at least LongLength characters (any length works, but a short
    // one is cheaper through WriteBuffer)
    void WriteLong(const void* ptr, size_t length);

    void WriteValue(const InternalValue& val)
    {
        if (m_writer)
        {
            m_writer->WriteValue(val);
        }
        else if (m_charSize == 1)
        {
            WriteValueTo<char>(val);
        }
        else
        {
            WriteValueTo<wchar_t>(val);
        }
    }

    // Appends the buffered output to the target string, or writes it to the sink
    void Flush();
    // Flush for an inner string stream (InnerString), which checks the target's growth; RenderToString calls it
    void FlushInner();
    // The end of a piece Jinja2's generate() yields (RenderOptions::writeEachPiece): what is buffered goes to
    // the sink as one Write, an empty one too, as Jinja2 yields '' for `{{ '' }}` or an empty macro call
    void FlushPiece();
    // Whether the output goes to a host's sink, which may run a render on this thread while
    // the stream still needs a fragment: such fragments must not live in a per-thread
    // scratch buffer that the render reuses (the HTML-escape buffer, WriteEscaped)
    [[nodiscard]] bool ReachesSink() const { return m_sink != nullptr; }
    // The characters written to the sink so far (Settings::Limits::maxOutputSize)
    [[nodiscard]] const size_t& SinkWritten() const { return m_sinkWritten; }
    // The characters this stream has taken since its target was given: the target's size (so including what the
    // string held before the render) or the sink's count, and the buffered part. Off the hot path: the assistant
    // token mask asks it at a generation block's ends (RenderOptions::generationSpans). 0 for a writer stream
    [[nodiscard]] size_t Written() const
    {
        size_t written = static_cast<size_t>(m_cur - m_buffer) / m_charSize;
        if (m_sink)
        {
            written += m_sinkWritten;
        }
        else if (m_target)
        {
            written += m_charSize == 1 ? static_cast<const std::string*>(m_target)->size() : static_cast<const std::wstring*>(m_target)->size();
        }
        return written;
    }
    // Each piece of output goes to the sink on its own (RenderOptions::writeEachPiece): a body flushes the
    // stream after each of its nodes. Only the render's own stream is set; a stream that gathers a part of
    // the output (a `{% set %}` block, a macro's result) never is
    class HeldPiece;
    struct HeldPieceDelete
    {
        void operator()(HeldPiece* held) const noexcept;
    };
    // The piece a render that writes each piece gathers: the render keeps it while the stream writes
    using HeldPieceOwner = std::unique_ptr<HeldPiece, HeldPieceDelete>;
    // `markupOut`: where the end of each piece says whether it is Markup (RenderOptions::pieceIsMarkup), or null
    [[nodiscard]] HeldPieceOwner WriteEachPiece(bool* markupOut = nullptr);
    // The piece that ends next is Markup in Jinja2's generate() (docs/tasks/0493); the end of a piece forgets it.
    // Asked only where the stream writes each piece (WritesEachPiece): a held piece of a macro ignores it
    void MarkPiece(bool markup) noexcept;
    // The end of a body's statement in a render that writes each piece: Flush, and the end of a piece unless
    // one is held (PieceHold). Only such a render calls it, so Flush stays as the usual render has it
    void FlushStatement();
    // The end of a render that writes each piece: what is gathered goes to the sink
    void EndPieces();
    [[nodiscard]] bool WritesEachPiece() const noexcept { return m_eachPiece; }
    // A macro's output is one piece in Jinja2, as it is the value its call returns (so are super(), self.b()
    // and a recursive loop, which Jinja2 buffers): the body does not flush the stream while this lives, and
    // what overflows the buffer is held until the piece ends, so that the piece reaches the sink in one Write
    class PieceHold
    {
    public:
        // Writes the stream only when it writes each piece: the usual render reads one flag
        explicit PieceHold(OutStream& os) noexcept
            : m_os(os)
            , m_eachPiece(os.m_eachPiece)
        {
            if (m_eachPiece)
            {
                os.m_eachPiece = false;
                os.m_holding = true;
            }
        }
        ~PieceHold()
        {
            if (m_eachPiece)
            {
                m_os.m_eachPiece = true;
                m_os.m_holding = false;
            }
        }
        PieceHold(const PieceHold&) = delete;
        PieceHold& operator=(const PieceHold&) = delete;
        PieceHold(PieceHold&&) = delete;
        PieceHold& operator=(PieceHold&&) = delete;

    private:
        OutStream& m_os;
        bool m_eachPiece;
    };
    // Where the output stood: for a call whose output Jinja2 buffers and drops when the call stops (docs/tasks/0479).
    // While a mark of a sink stream lives, what would reach the sink is spilled into a string of the stream instead
    // (docs/tasks/0499): the sink gets it once the outermost mark is gone, at the next write to the sink, flush or
    // mark, as it gets the buffer. Spilled output counts as written (maxOutputSize, generation spans). Made by GetMark;
    // it stays where it was made (`const auto mark = os.GetMark();`)
    class Mark
    {
    public:
        ~Mark()
        {
            if (m_os)
            {
                m_os->m_hold -= HoldPerMark;
            }
        }
        Mark(const Mark&) = delete;
        Mark(Mark&&) = delete;
        Mark& operator=(const Mark&) = delete;
        Mark& operator=(Mark&&) = delete;

    private:
        friend class OutStream;
        Mark(OutStream* os, size_t base, unsigned char* cur, size_t spill, size_t overflows) noexcept
            : m_os(os)
            , m_base(base)
            , m_cur(cur)
            , m_spill(spill)
            , m_overflows(overflows)
        {
        }

        // The sink stream whose spilling the mark keeps on; null for a string target or a writer
        OutStream* m_os;
        // The target string's size, or the characters written to the sink, spilled ones included
        size_t m_base;
        // The end of the buffered part
        unsigned char* m_cur;
        // The bytes spilled
        size_t m_spill;
        // The spill's overflows so far (m_spillOverflows)
        size_t m_overflows;
    };
    // A stream with a target string has no sink, as WriteLong relies on
    [[nodiscard]] Mark GetMark()
    {
        if (m_sink && !m_writer)
        {
            // What an earlier call that returned held back goes first: a call returns into its caller's statement,
            // so the next call or write after it delivers, and the stream holds at most one outermost call's output
            if (m_hold == HoldSpilled)
            {
                DeliverSpill();
            }
            m_hold += HoldPerMark;
            return { this, m_sinkWritten, m_cur, SpillSize(), m_spillOverflows };
        }
        return { nullptr, m_target ? TargetSize() : 0, m_cur, 0, 0 };
    }
    // Drops what was written since `mark`; false for a writer stream. A string target takes it back from the string,
    // a sink stream from the buffer and what it spilled
    [[nodiscard]] bool RollbackTo(const Mark& mark);
    // The sink a writer stream made from this one passes on (ReachesSink)
    [[nodiscard]] void* SinkToPassOn() const { return m_sink; }

private:
    // The buffer holds this many characters of the target's type: a wide stream gets as
    // many characters as a narrow one, so it flushes as often (docs/tasks/0132)
    static constexpr size_t BufferLength = 512;

    // Most fragments are a few bytes: copy them inline rather than call memcpy
    void CopyToBuffer(const void* ptr, size_t bytes)
    {
        const auto* src = static_cast<const unsigned char*>(ptr);
        unsigned char* dst = m_cur;
        m_cur = dst + bytes;
        if (bytes > 16)
        {
            std::memcpy(dst, src, bytes);
        }
        else if (bytes >= 8)
        {
            CopyEnds<std::uint64_t>(dst, src, bytes);
        }
        else if (bytes >= 4)
        {
            CopyEnds<std::uint32_t>(dst, src, bytes);
        }
        else if (bytes != 0)
        {
            const unsigned char first = src[0];
            const unsigned char middle = src[bytes / 2];
            const unsigned char last = src[bytes - 1];
            dst[0] = first;
            dst[bytes / 2] = middle;
            dst[bytes - 1] = last;
        }
    }
    // Copies sizeof(T) <= bytes <= 2 * sizeof(T) bytes as two words that may overlap
    template<typename T>
    static void CopyEnds(unsigned char* dst, const unsigned char* src, size_t bytes)
    {
        T head{};
        T tail{};
        std::memcpy(&head, src, sizeof(T));
        std::memcpy(&tail, src + bytes - sizeof(T), sizeof(T));
        std::memcpy(dst, &head, sizeof(T));
        std::memcpy(dst + bytes - sizeof(T), &tail, sizeof(T));
    }
    void WriteBufferSlow(const void* ptr, size_t length);
    void WriteAscii(const char* str, size_t length);
    template<typename CharT>
    void WriteInt(int64_t value);
    void WriteBool(bool value);
    template<typename StringT>
    void WriteString(const StringT& str)
    {
        WriteBuffer(str.data(), str.size());
    }
    void FlushBuffer();
    // The characters in the target string, which the stream must have
    [[nodiscard]] size_t TargetSize() const
    {
        return m_charSize == 1 ? static_cast<const std::string*>(m_target)->size() : static_cast<const std::wstring*>(m_target)->size();
    }
    void AppendToTarget(const void* ptr, size_t bytes);
    // AppendToTarget for a stream that is not an inner string (Flush)
    void AppendToOuter(const void* ptr, size_t bytes);
    // Appends to the target string, which the stream must have
    void AppendToString(const void* ptr, size_t bytes);
    // AppendToTarget for an inner string target (InnerString), out of line
    void AppendToInner(const void* ptr, size_t bytes);
    // An inner string target grew (InnerString): checks its length and charges its new room
    void NoteInnerGrowth();
    void ReleaseCharged() noexcept;
    void WriteToSink(const void* ptr, size_t bytes);
    void EndPiece(bool writeEmpty);
    // What a mark keeps from the sink (Mark): the bytes in the spill, and the spill's ends
    [[nodiscard]] size_t SpillSize() const noexcept;
    void Spill(const void* ptr, size_t bytes);
    // A write to the sink while the stream holds output back: spilled (true) or written after the spill (false)
    bool HoldBack(const void* ptr, size_t bytes);
    void DeliverSpill();
    void TruncateSpill(size_t bytes) noexcept;
    template<typename CharT>
    void WriteValueTo(const InternalValue& val);
    template<typename CharT>
    void WriteRendered(const InternalValue& val);

    StreamWriter* m_writer = nullptr;
    // The target string: std::string or std::wstring by m_charSize
    void* m_target = nullptr;
    // Or the target sink: OutputSink or OutputSinkW by m_charSize. A writer stream that
    // writes on to a sink stream holds that stream's sink too, but never writes to it: every
    // write of a writer stream goes to the writer
    void* m_sink = nullptr;
    size_t m_sinkWritten = 0;
    size_t m_charSize = 1;
    // A render that writes each piece gathers a piece in this sink, which stands in for the host's (m_sink) until
    // the piece ends: the sink's path is the usual one, and tests nothing more
    // Made by WriteEachPiece on a sink stream and owned by the render (HeldPieceOwner): a stream that writes no
    // piece pays one pointer
    HeldPiece* m_held = nullptr;
    // The output a sink stream holds back while a mark lives (Mark), made at the first spill and reused
    HeldPieceOwner m_spill;
    // The times the spill outgrew MaxSequenceSize characters and went to the sink while marks lived: a mark taken
    // before can no longer take its output back, so that a call's held output stays bounded as a value is
    size_t m_spillOverflows = 0;
    // What a sink stream holds back (Mark): HoldPerMark for each mark that lives, plus HoldSpilled while the spill
    // may hold output. One word, so that a write to the sink tests one value
    static constexpr size_t HoldSpilled = 1;
    static constexpr size_t HoldPerMark = 2;
    size_t m_hold = 0;
    // The bytes of an inner string target's room charged to the render's memory budget (InnerString)
    std::uint64_t m_charged = 0;
    // [m_buffer, m_cur) is output not yet in the target, [m_cur, m_end) the room left. A
    // narrow stream uses the first BufferLength bytes only. A writer stream has no room, so
    // every write takes the slow path to the writer
    alignas(wchar_t) unsigned char m_buffer[BufferLength * sizeof(wchar_t)];
    unsigned char* m_cur = m_buffer;
    unsigned char* m_end = m_buffer + BufferLength;
    // Last: before m_buffer it pads to the alignas, which MSVC reports (C4324)
    bool m_eachPiece = false;
    // The target is a string the render makes inside itself (InnerString)
    bool m_inner = false;
    // A PieceHold of a stream that writes each piece lives: a statement's end ends no piece
    bool m_holding = false;
};

// Renders into a new string with `render(OutStream&)` and returns it
template<typename Callback, typename Fn>
TargetString RenderToString(Callback* callback, Fn&& render)
{
    TargetString result;
    auto stream = callback->GetStreamOnString(result);
    const OutStream::InnerCharge charge(stream);
    std::forward<Fn>(render)(stream);
    stream.FlushInner();
    return result;
}

} // namespace v2
} // namespace jinja2

#endif // JINJA2CPP_SRC_OUT_STREAM_H
