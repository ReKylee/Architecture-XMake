set_xmakever("3.1.3")
set_project("Architecture")
set_languages("c++26")
set_defaultmode("debug")
set_warnings("all")

if is_host("windows") then
    set_defaultplat("mingw")
    set_defaultarchs("mingw|x86_64")
    -- SDL's upstream package uses CMake internally. Do not require mingw32-make.
    set_policy("package.cmake_generator.ninja", true)
end

add_addons("xclang")
set_toolchains("@addon/xclang/xclang")

add_rules("mode.debug", "mode.release", "mode.releasedbg")
add_rules("plugin.compile_commands.autoupdate", {
    outputdir = "build",
    lsp = "clangd"
})

set_policy("package.requires_lock", true)
add_requires("libsdl3 3.4.20", {system = false, configs = {shared = false}})

includes("Core", "App", "Tests")
