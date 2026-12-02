cmake_minimum_required(VERSION 3.20)

# Single source of truth for the version is source/NurMicroApi.h.
file(STRINGS source/NurMicroApi.h _nur_version_lines REGEX "^#define[ \t]+NUR_MICRO_API_VERSION_(MAJOR|MINOR|PATCH)[ \t]")
foreach(_part MAJOR MINOR PATCH)
    string(REGEX MATCH "NUR_MICRO_API_VERSION_${_part}[ \t]+([0-9]+)" _ "${_nur_version_lines}")
    set(_nur_version_${_part} "${CMAKE_MATCH_1}")
endforeach()

project(NurMicroApi
    VERSION ${_nur_version_MAJOR}.${_nur_version_MINOR}.${_nur_version_PATCH}
    LANGUAGES C)

option(NUR_BUILD_EXAMPLES "Build the console samples under examples/" ON)
option(NUR_BUILD_TOOLS "Build the tools under tools/" ON)

# Configuration header passed to the library and everything that links it as NUR_INCLUDE_CONFIG.
# It must be visible to both: NurMicroApi.c includes NurApiConfig.h, but applications only see
# the defaults block in NurMicroApi.h, so options set in only one place silently mismatch.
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
set_target_properties(nurmicroapi PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
if(NOT NUR_CONFIG_HEADER STREQUAL "")
    target_compile_definitions(nurmicroapi PUBLIC NUR_INCLUDE_CONFIG=${NUR_CONFIG_HEADER})
    target_include_directories(nurmicroapi PUBLIC ${NUR_CONFIG_DIR})
endif()
if(MSVC)
    target_compile_definitions(nurmicroapi PUBLIC _CRT_SECURE_NO_WARNINGS)
endif()

# Strict warnings for code in this repository other than the library itself.
function(nur_strict_warnings target)
    if(MSVC)
        # C4201: the API's protocol structs intentionally use nameless unions.
        target_compile_options(${target} PRIVATE /W4 /WX /wd4201)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Werror)
    endif()
endfunction()
