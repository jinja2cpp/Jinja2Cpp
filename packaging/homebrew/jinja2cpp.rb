class Jinja2cpp < Formula
  desc "C++ implementation of the Jinja2 template engine"
  homepage "https://jinja2cpp.github.io/"
  url "https://github.com/jinja2cpp/Jinja2Cpp/archive/refs/tags/v2.0.0.tar.gz"
  sha256 "0000000000000000000000000000000000000000000000000000000000000000"
  license "MPL-2.0"

  depends_on "cmake" => [:build, :test]
  depends_on "fast_float" => :build
  depends_on "ninja" => :build
  depends_on "expected-lite"
  depends_on "fmt"

  def install
    args = %w[
      -DJINJA2CPP_DEPS_MODE=external
      -DJINJA2CPP_BUILD_SHARED=ON
      -DJINJA2CPP_BUILD_TESTS=OFF
      -DJINJA2CPP_STRICT_WARNINGS=OFF
    ]
    system "cmake", "-S", ".", "-B", "build", "-G", "Ninja", *args, *std_cmake_args
    system "cmake", "--build", "build"
    system "cmake", "--install", "build"
    pkgshare.install "packaging/consumer"
  end

  test do
    cp_r pkgshare/"consumer/.", testpath
    system "cmake", "-S", ".", "-B", "build", *std_cmake_args
    system "cmake", "--build", "build"
    system "./build/jinja2cpp_consumer"
  end
end
