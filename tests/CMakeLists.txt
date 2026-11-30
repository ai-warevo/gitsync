find_package(Catch2 REQUIRED)

add_executable(gitsync_tests gitsync_tests.cpp utils_tests.cpp)
target_link_libraries(gitsync_tests PRIVATE aw::gitsync_core Catch2::Catch2WithMain)
target_compile_features(gitsync_tests PRIVATE cxx_std_23)
set_target_properties(gitsync_tests PROPERTIES
    CXX_SCAN_FOR_MODULES ON
    CXX_MODULE_STD ON
)

if(GITSYNC_WARNINGS_AS_ERRORS)
    if(MSVC)
        target_compile_options(gitsync_tests PRIVATE /WX)
    else()
        target_compile_options(gitsync_tests PRIVATE -Werror)
    endif()
endif()

add_test(NAME gitsync COMMAND gitsync_tests)
