cmake_minimum_required(VERSION 3.20)

# Single source of truth for the version is source/NurMicroApi.h; re-configure when it changes.
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS source/NurMicroApi.h)
file(STRINGS source/NurMicroApi.h _nur_version_lines REGEX "^#define[ \t]+NUR_MICRO_API_VERSION_(MAJOR|MINOR|PATCH)[ \t]")
foreach(_part MAJOR MINOR PATCH)
    if(NOT "${_nur_version_lines}" MATCHES "NUR_MICRO_API_VERSION_${_part}[ \t]+([0-9]+)")
        message(FATAL_ERROR "NUR_MICRO_API_VERSION_${_part} not found in source/NurMicroApi.h")
    endif()
    set(_nur_version_${_part} "${CMAKE_MATCH_1}")
endforeach()

project(NurMicroApi
    VERSION ${_nur_version_MAJOR}.${_nur_version_MINOR}.${_nur_version_PATCH}
    LANGUAGES C)

# Samples and tools are built by default only when this is the top-level project,
# so embedding the library (add_subdirectory/FetchContent) does not pull in the sample config.
string(COMPARE EQUAL "${CMAKE_SOURCE_DIR}" "${CMAKE_CURRENT_SOURCE_DIR}" _nur_is_top_level)
option(NUR_BUILD_EXAMPLES "Build the console samples under examples/" ${_nur_is_top_level})
option(NUR_BUILD_TOOLS "Build the tools under tools/" ${_nur_is_top_level})

# Header passed as NUR_INCLUDE_CONFIG to the library *and* everything linking it: NurMicroApi.c
# includes NurApiConfig.h, but applications only see the defaults block in NurMicroApi.h, so an
# option set on one side only would silently mismatch.
set(NUR_CONFIG_HEADER "" CACHE STRING "Header name passed as NUR_INCLUDE_CONFIG (empty = none)")
set(NUR_CONFIG_DIR "" CACHE PATH "Directory containing NUR_CONFIG_HEADER")
if(NUR_CONFIG_HEADER STREQUAL "" AND (NUR_BUILD_EXAMPLES OR NUR_BUILD_TOOLS))
    set(NUR_CONFIG_HEADER nur_sample_config.h)
    set(NUR_CONFIG_DIR ${CMAKE_CURRENT_SOURCE_DIR}/examples/common)
endif()

add_library(nurmicroapi STATIC
    source/NurMicroApi.c
    source/NurMicroApi.h
    source/NurProtocol.h
    source/NurApiConfig.h
)
target_include_directories(nurmicroapi PUBLIC source)
target_compile_features(nurmicroapi PUBLIC c_std_99)
if(NOT NUR_CONFIG_HEADER STREQUAL "")
    target_compile_definitions(nurmicroapi PUBLIC NUR_INCLUDE_CONFIG=${NUR_CONFIG_HEADER})
    target_include_directories(nurmicroapi PUBLIC ${NUR_CONFIG_DIR})
endif()

# Strict warnings for code in this repository other than the library itself (gcc/clang/MinGW).
function(nur_strict_warnings target)
    target_compile_options(${target} PRIVATE -Wall -Wextra -Werror)
endfunction()

if(NUR_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()
