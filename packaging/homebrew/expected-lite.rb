class ExpectedLite < Formula
  desc "Expected objects for C++11 and later in a single-file header-only library"
  homepage "https://github.com/nonstd-lite/expected-lite"
  url "https://github.com/nonstd-lite/expected-lite/archive/refs/tags/v0.10.0.tar.gz"
  sha256 "cfe082e4ffedeeedac47763504102646a39c080599c7c1fe99299d6a1f99af92"
  license "BSL-1.0"

  depends_on "cmake" => [:build, :test]

  def install
    system "cmake", "-S", ".", "-B", "build", "-DEXPECTED_LITE_OPT_BUILD_TESTS=OFF", *std_cmake_args
    system "cmake", "--install", "build"
  end

  test do
    (testpath/"main.cpp").write <<~CPP
      #include <nonstd/expected.hpp>
      int main() { return nonstd::expected<int, int>(0).value(); }
    CPP
    system ENV.cxx, "-std=c++17", "main.cpp", "-I#{include}", "-o", "main"
    system "./main"
  end
end
