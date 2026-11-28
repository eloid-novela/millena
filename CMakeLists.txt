cmake_minimum_required(VERSION 3.20)
project(millena VERSION 1.0.0 LANGUAGES CXX)

include(GNUInstallDirs)
include(CTest)
include(FetchContent)

if(POLICY CMP0135)
	cmake_policy(SET CMP0135 NEW)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(MILLENA_WARNINGS -Wall -Wextra -Wpedantic)

find_package(nlohmann_json 3.10 QUIET)
if(NOT nlohmann_json_FOUND)
	FetchContent_Declare(nlohmann_json
		URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
	)
	FetchContent_MakeAvailable(nlohmann_json)
endif()

set(MILLENA_DEFAULT_CONFIG "${CMAKE_INSTALL_FULL_SYSCONFDIR}/millena/millena.json")

add_library(millena_lib STATIC
	src/app.cpp
	src/cli.cpp
	src/config.cpp
	src/limiter.cpp
	src/logger.cpp
	src/network_controller.cpp
	src/period.cpp
	src/sysfs_stats.cpp
	src/usage_state.cpp
)
target_include_directories(millena_lib PUBLIC ${PROJECT_SOURCE_DIR}/include)
target_link_libraries(millena_lib PRIVATE nlohmann_json::nlohmann_json)
target_compile_definitions(millena_lib PRIVATE
	MILLENA_VERSION="${PROJECT_VERSION}"
	MILLENA_DEFAULT_CONFIG="${MILLENA_DEFAULT_CONFIG}"
)
target_compile_options(millena_lib PRIVATE ${MILLENA_WARNINGS})

add_executable(millena src/main.cpp)
target_link_libraries(millena PRIVATE millena_lib)
target_compile_options(millena PRIVATE ${MILLENA_WARNINGS})

configure_file(systemd/millena.service.in ${PROJECT_BINARY_DIR}/millena.service @ONLY)

install(TARGETS millena RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES configs/millena.json DESTINATION ${CMAKE_INSTALL_SYSCONFDIR}/millena)
install(FILES ${PROJECT_BINARY_DIR}/millena.service DESTINATION lib/systemd/system)

if(BUILD_TESTING)
	add_subdirectory(tests)
endif()
