-- Kept in sync with CMakeLists.txt (C++20, same sources and dependencies).
set_project("millena")
set_version("1.0.0")
set_languages("c++20")

add_rules(
    "mode.debug",
    "mode.release",
    "plugin.compile_commands.autoupdate"
)

add_requires("nlohmann_json")
add_requires("gtest", {configs = {main = true}})

target("millena_lib")
    set_kind("static")
    add_includedirs("include", {public = true})
    add_files("src/*.cpp|main.cpp")
    add_packages("nlohmann_json")
    add_defines('MILLENA_VERSION="1.0.0"')
    add_cxxflags("-Wall", "-Wextra", "-Wpedantic")

target("millena")
    set_kind("binary")
    add_deps("millena_lib")
    add_files("src/main.cpp")
    add_cxxflags("-Wall", "-Wextra", "-Wpedantic")

    -- Local development config: xmake run millena --config configurations.json
    after_build(function (target)
        os.cp("resources/*", target:targetdir())
    end)

target("millena_tests")
    set_kind("binary")
    set_default(false)
    add_deps("millena_lib")
    add_files("tests/*.cpp")
    add_packages("gtest")
    add_tests("default")
