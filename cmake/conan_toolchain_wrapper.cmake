# Wrapper for Conan toolchain to enable experimental C++ std module support before compiler detection
set(CMAKE_EXPERIMENTAL_CXX_IMPORT_STD "451f2fe2-a8a2-47c3-bc32-94786d8fc91b")

# Include the actual Conan toolchain via environment variable path set by CMakePresets
if(DEFINED ENV{CONAN_TOOLCHAIN_PATH})
  include("$ENV{CONAN_TOOLCHAIN_PATH}")
else()
  message(FATAL_ERROR "CONAN_TOOLCHAIN_PATH environment variable not set")
endif()




