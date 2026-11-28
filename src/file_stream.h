#ifndef JINJA2CPP_SRC_FILE_STREAM_H
#define JINJA2CPP_SRC_FILE_STREAM_H

// The one place a file stream is created and deleted (docs/tasks/0603). CharFileStreamPtr carries
// a plain function as its deleter, so the owner of a stream made here is the returned pointer and
// nothing else touches the raw pointer: the ownership checks are satisfied once, here, instead of
// at every filesystem handler.

#include <jinja2cpp/filesystem_handler.h>

#include <istream>
#include <utility>

namespace jinja2
{
inline namespace v2
{
namespace detail
{

// std::basic_istream has a virtual destructor, so the base pointer is enough to delete a derived stream
template<typename CharT>
void DeleteFileStream(std::basic_istream<CharT>* stream) noexcept
{
    delete stream; // NOLINT(cppcoreguidelines-owning-memory): the deleter of FileStreamPtr, the only owner
}

} // namespace detail

// An empty pointer whose deleter is the one MakeFileStream installs, to be assigned a stream later
template<typename CharT>
[[nodiscard]] FileStreamPtr<CharT> NoFileStream()
{
    return FileStreamPtr<CharT>(nullptr, &detail::DeleteFileStream<CharT>);
}

// A new `Stream` (a std::basic_istream derived class) owned by the returned pointer
template<typename Stream, typename... Args>
[[nodiscard]] FileStreamPtr<typename Stream::char_type> MakeFileStream(Args&&... args)
{
    // NOLINTNEXTLINE(cppcoreguidelines-owning-memory): handed to the pointer in the same expression
    return FileStreamPtr<typename Stream::char_type>(new Stream(std::forward<Args>(args)...), &detail::DeleteFileStream<typename Stream::char_type>);
}

} // namespace v2
} // namespace jinja2

#endif // JINJA2CPP_SRC_FILE_STREAM_H
