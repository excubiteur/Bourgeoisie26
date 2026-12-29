# Bourgeoisie26

A library for the propertied classes: annotate members, then enumerate, read and write them through C++26 reflection.

## Requirements

GCC 16.2 (`-freflection`, `import std`), CMake 4.5+, Ninja, Conan 2.
Needs `metautils26`; the `PropertyInitDemo` example also needs `stringconverter26`. Run `conan create` in those repos first.

## Build

```sh
conan profile detect --exist-ok
conan create . -pr conan/profiles/gcc16 --build=missing   # package, run examples and test_package
conan build  . -pr conan/profiles/gcc16 --build=missing   # work inside this repo
```

Add `-c tools.build:skip_test=True` to leave the examples out.
Edit the compiler paths in `conan/profiles/gcc16` if GCC is not in `/opt/gcc-16.2.0`.

## Use

```python
self.requires("bourgeoisie26/0.1.0")
```

```cmake
set(CMAKE_CXX_MODULE_STD ON)
add_compile_options(-freflection)   # also applies to the std module
find_package(Bourgeoisie26 CONFIG REQUIRED)
target_link_libraries(app PRIVATE Bourgeoisie26::Bourgeoisie26)
```

## Examples

`PropertiesTutorial`: the annotations and `Properties<T>`.
`PropertyInitDemo`: initialise a propertied object from text.

Extracted from [CppUtils26](https://github.com/excubiteur/CppUtils26). Public domain (Unlicense).
