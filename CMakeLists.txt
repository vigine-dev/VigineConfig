cmake_minimum_required(VERSION 3.25)

include(${CMAKE_CURRENT_LIST_DIR}/cmake/VigineConfigVersionFile.cmake)
vigineconfig_read_version_file(${CMAKE_CURRENT_LIST_DIR}/VERSION)
project(VigineConfig VERSION ${VERSION_FILE_RELEASED} LANGUAGES CXX)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${CMAKE_CURRENT_LIST_DIR}/VERSION)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(VIGINECONFIG_BUILD_TESTS "Build VigineConfig tests (they come from VigineUnitTest)" ON)

# VigineUnitTest brings the tests and the checks a build may carry (VIGINE_SANITIZER, VIGINE_COVERAGE); it is
# found from CMAKE_PREFIX_PATH (<root>/install/<variant>).
if(VIGINECONFIG_BUILD_TESTS OR VIGINE_SANITIZER OR VIGINE_COVERAGE)
    find_package(VigineUnitTest 0.1 REQUIRED)
endif()

# VigineFormat is found from CMAKE_PREFIX_PATH (<root>/install/<variant>).
find_package(VigineFormat REQUIRED)

set(VIGINECONFIG_SOURCES
    src/configkey.cpp
    src/configtree.cpp
    src/releaseindex.cpp
    src/schemaregistry.cpp
    src/tomlcodec.cpp
    src/version.cpp)
list(TRANSFORM VIGINECONFIG_SOURCES PREPEND ${CMAKE_CURRENT_SOURCE_DIR}/)
set_source_files_properties(${CMAKE_CURRENT_SOURCE_DIR}/src/version.cpp PROPERTIES
    COMPILE_DEFINITIONS VIGINECONFIG_RELEASED_VERSION="${PROJECT_VERSION}")

set(VIGINECONFIG_GENERATED_INCLUDE ${CMAKE_CURRENT_BINARY_DIR}/generated)
# VigineConfig is a shared library: it exports only its own interfaces, factories, value
# classes and free functions (marked VIGINECONFIG_API); everything else stays hidden inside.
add_library(vigineconfig SHARED ${VIGINECONFIG_SOURCES})

include(GenerateExportHeader)
generate_export_header(vigineconfig
    BASE_NAME VIGINECONFIG
    EXPORT_MACRO_NAME VIGINECONFIG_API
    EXPORT_FILE_NAME ${VIGINECONFIG_GENERATED_INCLUDE}/vigine/config/vigineconfig_export.h)

# Visibility, stated for every system rather than left to the defaults:
#  - hidden by default for C++ (a symbol is exported only when marked VIGINECONFIG_API);
#  - inline member functions hidden as well;
#  - on Windows nothing is exported unless dllexport-marked (no export-all);
#  - macOS: hidden visibility is the whole mechanism, the dylib exports what is marked and no more.
set_target_properties(vigineconfig PROPERTIES
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN ON
    WINDOWS_EXPORT_ALL_SYMBOLS OFF
    POSITION_INDEPENDENT_CODE ON)
# A private STL member in an exported class is intended: the data is not part of the ABI contract.
if(MSVC)
    target_compile_options(vigineconfig PUBLIC /wd4251)
endif()

target_include_directories(vigineconfig
    PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    PUBLIC $<BUILD_INTERFACE:${VIGINECONFIG_GENERATED_INCLUDE}>
    PUBLIC $<INSTALL_INTERFACE:include>)
target_link_libraries(vigineconfig PRIVATE VigineFormat::VigineFormat)

# Linux: nothing from a linked library leaves through this one, and a version script exports only
# the vigine symbols, so the standard library's weak template instantiations stay private too.
if(UNIX AND NOT APPLE)
    target_link_options(vigineconfig PRIVATE
        "LINKER:--exclude-libs,ALL"
        "LINKER:--version-script=${CMAKE_CURRENT_SOURCE_DIR}/cmake/vigineconfig.map")
    set_property(TARGET vigineconfig APPEND PROPERTY LINK_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/cmake/vigineconfig.map)
endif()

# --- package -------------------------------------------------------------
# Our own headers and the library are installed; VigineFormat is a dependency the package config finds.
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
install(TARGETS vigineconfig EXPORT VigineConfigTargets
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR} FILES_MATCHING PATTERN "*.h")
install(FILES ${VIGINECONFIG_GENERATED_INCLUDE}/vigine/config/vigineconfig_export.h
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/vigine/config)
set(VIGINECONFIG_PACKAGE_DIR ${CMAKE_INSTALL_LIBDIR}/cmake/VigineConfig)
install(EXPORT VigineConfigTargets NAMESPACE VigineConfig:: FILE VigineConfigTargets.cmake
    DESTINATION ${VIGINECONFIG_PACKAGE_DIR})
configure_package_config_file(cmake/VigineConfigConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/VigineConfigConfig.cmake
    INSTALL_DESTINATION ${VIGINECONFIG_PACKAGE_DIR})
write_basic_package_version_file(${CMAKE_CURRENT_BINARY_DIR}/VigineConfigConfigVersion.cmake
    VERSION ${PROJECT_VERSION} COMPATIBILITY SameMajorVersion)
install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/VigineConfigConfig.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/VigineConfigConfigVersion.cmake
    DESTINATION ${VIGINECONFIG_PACKAGE_DIR})

# --- tests ---------------------------------------------------------------
if(VIGINECONFIG_BUILD_TESTS)
    enable_testing()
    vigine_unit_add_tests(vigineconfig-test SOURCES
        test/configkey_test.cpp
        test/configtree_test.cpp
        test/configvalue_test.cpp
        test/releaseindex_test.cpp
        test/schemaregistry_test.cpp
        test/smoke_test.cpp
        test/tomlcodec_test.cpp)
    target_link_libraries(vigineconfig-test PRIVATE vigineconfig)

    # The library as the engine uses it, for the component scenarios of test/component/uses: a program, not a suite --
    # the scenarios run it with one command and read the JSON line it prints.
    add_executable(vigineconfig_uses test/component/uses/program/main.cpp)
    target_link_libraries(vigineconfig_uses PRIVATE vigineconfig)

    # The release index written, read and compared, one order a run, for the scenarios of test/component/releaseindex.
    add_executable(vigineconfig_releaseindex test/component/releaseindex/program/main.cpp)
    target_link_libraries(vigineconfig_releaseindex PRIVATE vigineconfig)

    # Settings read, taken and written, one order a run, for the scenarios of test/component/settings.
    add_executable(vigineconfig_settings test/component/settings/program/main.cpp)
    target_link_libraries(vigineconfig_settings PRIVATE vigineconfig)

    # A module as the engine's kernel opens one, for the scenario that asks whether it catches the library's errors by type.
    add_library(vigineconfig_usesmodule MODULE test/component/uses/program/module.cpp)
    target_link_libraries(vigineconfig_usesmodule PRIVATE vigineconfig)
    set_target_properties(vigineconfig_usesmodule PROPERTIES PREFIX "" CXX_VISIBILITY_PRESET hidden VISIBILITY_INLINES_HIDDEN ON
        LIBRARY_OUTPUT_DIRECTORY "$<TARGET_FILE_DIR:vigineconfig_uses>")
    if(NOT WIN32)
        set_target_properties(vigineconfig_usesmodule PROPERTIES SUFFIX ".so")
    endif()
    if(UNIX AND NOT APPLE)
        target_link_options(vigineconfig_usesmodule PRIVATE
            "LINKER:--version-script=${CMAKE_CURRENT_SOURCE_DIR}/test/component/uses/program/module.map")
    endif()
    target_link_libraries(vigineconfig_uses PRIVATE ${CMAKE_DL_LIBS})
    add_dependencies(vigineconfig_uses vigineconfig_usesmodule)
endif()

# Once every target is declared, the tests included.
if(VigineUnitTest_FOUND)
    vigine_apply_quality(${PROJECT_SOURCE_DIR})
endif()
