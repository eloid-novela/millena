find_package(GTest QUIET)
if(NOT GTest_FOUND)
	FetchContent_Declare(googletest
		URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.tar.gz
	)
	set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
	FetchContent_MakeAvailable(googletest)
endif()

add_executable(millena_tests
	cli_test.cpp
	config_test.cpp
	limiter_test.cpp
	period_test.cpp
	sysfs_stats_test.cpp
)
target_link_libraries(millena_tests PRIVATE millena_lib GTest::gtest_main)
target_compile_options(millena_tests PRIVATE ${MILLENA_WARNINGS})

include(GoogleTest)
gtest_discover_tests(millena_tests)
