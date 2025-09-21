set_project("libui")

set_languages("c89")
set_defaultmode("debug")

if not has_config("toolchain") then
  -- always try to build with clang
  set_toolchains("clang")
end

set_symbols("debug", "hidden")
set_strip("all")

add_cxxflags(
  "-Wall",
  "-Wextra",
  "-Wno-bit-int-extension",
  "-pedantic")

add_requires("libsdl3", {system = false})
add_requires("libsdl3_ttf", {system = false})

target("libui")
  set_kind("binary")
  add_files("src/*.c")
  add_packages("libsdl3")
  add_packages("libsdl3_ttf")
target_end()

