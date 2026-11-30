# Wrapper for Conan toolchain to enable experimental C++ std module support before compiler detection
set(CMAKE_EXPERIMENTAL_CXX_IMPORT_STD "451f2fe2-a8a2-47c3-bc32-94786d8fc91b" CACHE STRING "")

# Include the actual Conan toolchain
include("${CONAN_TOOLCHAIN_FILE}")
