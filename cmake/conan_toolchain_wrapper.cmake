# Wrapper for Conan toolchain to enable experimental C++ std module support before compiler detection
set(CMAKE_EXPERIMENTAL_CXX_IMPORT_STD "451f2fe2-a8a2-47c3-bc32-94786d8fc91b")

# Include the actual Conan toolchain from the binary directory
# CMakePresets sets binaryDir to ${sourceDir}/build/${presetName}
include("${CMAKE_BINARY_DIR}/conan_toolchain.cmake")
