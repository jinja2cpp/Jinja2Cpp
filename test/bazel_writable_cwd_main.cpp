// The main of the Bazel test binary whose cases write test_data in the working directory (docs/tasks/0697).
// CMake copies test/test_data beside the binary; under Bazel the working directory is the runfiles tree, where a
// write would reach the source file through its link. This copies the directory to the test's temporary directory
// and runs from there.
#include <gtest/gtest.h>

#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <system_error>

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);

    namespace fs = std::filesystem;
    std::error_code ec;
    const char* const tmp = std::getenv("TEST_TMPDIR");
    const fs::path work = (tmp ? fs::path(tmp) : fs::temp_directory_path(ec)) / "writable_cwd";
    fs::create_directories(work, ec);
    // A link in the runfiles tree is followed: the copy is of the file's content, and a regular file
    fs::copy("test/test_data", work / "test_data", fs::copy_options::recursive | fs::copy_options::overwrite_existing, ec);
    if (ec)
    {
        std::cerr << "cannot copy test/test_data to " << work.string() << ": " << ec.message() << '\n';
        return 2;
    }
    fs::current_path(work, ec);
    if (ec)
    {
        std::cerr << "cannot change to " << work.string() << ": " << ec.message() << '\n';
        return 2;
    }
    return RUN_ALL_TESTS();
}
