cmake_minimum_required(VERSION 4.5)
project(Bourgeoisie26 VERSION 0.1.0 LANGUAGES CXX)

# CMake fails to detect libstdc++ on some setups and then disables import std.
execute_process(
    COMMAND ${CMAKE_CXX_COMPILER} -print-file-name=libstdc++.modules.json
    OUTPUT_VARIABLE CMAKE_CXX_STDLIB_MODULES_JSON
    OUTPUT_STRIP_TRAILING_WHITESPACE)
set(CMAKE_CXX_COMPILER_IMPORT_STD_ERROR_MESSAGE "")

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_SCAN_FOR_MODULES ON)
set(CMAKE_CXX_MODULE_STD ON)   # needs Ninja
if(NOT DEFINED CMAKE_POSITION_INDEPENDENT_CODE)
    set(CMAKE_POSITION_INDEPENDENT_CODE ON)
endif()
add_compile_options(-freflection)

option(BOURGEOISIE26_BUILD_EXAMPLES "Build the examples" ${PROJECT_IS_TOP_LEVEL})
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

find_package(MetaUtils26 0.1 CONFIG REQUIRED)

add_library(Bourgeoisie26 STATIC)
add_library(Bourgeoisie26::Bourgeoisie26 ALIAS Bourgeoisie26)
set_target_properties(Bourgeoisie26 PROPERTIES EXPORT_NAME Bourgeoisie26)
target_sources(Bourgeoisie26 PUBLIC
    FILE_SET CXX_MODULES BASE_DIRS src FILES
        src/Bourgeoisie26.cppm
        src/GetterSetter.cppm
        src/Property.cppm)
target_compile_features(Bourgeoisie26 PUBLIC cxx_std_26)
target_compile_options(Bourgeoisie26 PUBLIC -freflection)
target_link_libraries(Bourgeoisie26 PUBLIC MetaUtils26::MetaUtils26)

if(BOURGEOISIE26_BUILD_EXAMPLES)
    enable_testing()
    add_executable(PropertiesTutorial examples/PropertiesTutorial.cpp)
    target_link_libraries(PropertiesTutorial PRIVATE Bourgeoisie26::Bourgeoisie26)
    add_test(NAME PropertiesTutorial COMMAND PropertiesTutorial)

    find_package(StringConverter26 0.1 CONFIG REQUIRED)
    add_executable(PropertyInitDemo examples/PropertyInitDemo.cpp)
    target_link_libraries(PropertyInitDemo PRIVATE Bourgeoisie26::Bourgeoisie26
        StringConverter26::StringConverter26)
    add_test(NAME PropertyInitDemo COMMAND PropertyInitDemo)
endif()

install(TARGETS Bourgeoisie26 EXPORT Bourgeoisie26Targets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    FILE_SET CXX_MODULES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/Bourgeoisie26)
set(config_dir ${CMAKE_INSTALL_LIBDIR}/cmake/Bourgeoisie26)
install(EXPORT Bourgeoisie26Targets NAMESPACE Bourgeoisie26::
    DESTINATION ${config_dir} CXX_MODULES_DIRECTORY modules)
configure_package_config_file(cmake/Bourgeoisie26Config.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/Bourgeoisie26Config.cmake INSTALL_DESTINATION ${config_dir})
write_basic_package_version_file(Bourgeoisie26ConfigVersion.cmake COMPATIBILITY SameMinorVersion)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/Bourgeoisie26Config.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/Bourgeoisie26ConfigVersion.cmake
    DESTINATION ${config_dir})
install(FILES LICENSE DESTINATION licenses)
