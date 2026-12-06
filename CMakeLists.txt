# CMakeLists.txt --- CMake project settings
#    ex) cmake -G "Visual Studio 9 2008"
#    ex) cmake -DCMAKE_BUILD_TYPE=Release -G "MSYS Makefiles"
##############################################################################

# CMake minimum version
cmake_minimum_required(VERSION 3.12)

# project name, version, and languages
project(mzimeja VERSION 1.0.1.8 LANGUAGES CXX)
if(NOT MSVC)
    enable_language(RC)
endif()

# -D_DEBUG or -DNDEBUG ?
set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -D_DEBUG")
set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -DNDEBUG")

# set output directory (build32/ and build64/)
if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(CMAKE_BINARY_DIR ${CMAKE_SOURCE_DIR}/build64)
else()
    set(CMAKE_BINARY_DIR ${CMAKE_SOURCE_DIR}/build32)
endif()
set(EXECUTABLE_OUTPUT_PATH ${CMAKE_BINARY_DIR})
set(LIBRARY_OUTPUT_PATH ${CMAKE_BINARY_DIR})

# Win32 or not?
if (NOT WIN32)
    message(FATAL_ERROR "To build this project, use Win32 C++ compiler")
endif(NOT WIN32)

set(CMAKE_FIND_LIBRARY_SUFFIXES ".a")
SET(BUILD_SHARED_LIBRARIES OFF)
if (CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    # using Clang
    SET(CMAKE_EXE_LINKER_FLAGS "-static -static-libgcc -static-libstdc++")

    SET(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -municode")
    SET(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -municode")
elseif (CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    # using GCC
    SET(CMAKE_EXE_LINKER_FLAGS "-static -static-libgcc -static-libstdc++")

    SET(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -municode")
    SET(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -municode")
endif()

# replace "/MD" with "/MT" (building without runtime DLLs)
if(MSVC)
    set(CompilerFlags
        CMAKE_C_FLAGS
        CMAKE_C_FLAGS_DEBUG
        CMAKE_C_FLAGS_RELEASE
        CMAKE_C_FLAGS_RELWITHDEBINFO
        CMAKE_CXX_FLAGS
        CMAKE_CXX_FLAGS_DEBUG
        CMAKE_CXX_FLAGS_RELEASE
        CMAKE_CXX_FLAGS_RELWITHDEBINFO)
    foreach(CompilerFlags ${CompilerFlags})
        string(REPLACE "/MD" "/MT" ${CompilerFlags} "${${CompilerFlags}}")
    endforeach()
endif()

if(MSVC)
    set(BUILD_TOOLS_DIR "${CMAKE_CURRENT_SOURCE_DIR}/build_tools")
    set(MCPP_EXECUTABLE "${BUILD_TOOLS_DIR}/mcpp.exe")
    set(WINDRES_EXECUTABLE "${BUILD_TOOLS_DIR}/windres.exe")
    if(NOT EXISTS "${MCPP_EXECUTABLE}" OR NOT EXISTS "${WINDRES_EXECUTABLE}")
        message(FATAL_ERROR "build_tools/mcpp.exe and build_tools/windres.exe are required for MSVC builds")
    endif()
endif()

function(add_project_resource target source encoding)
    if(NOT MSVC)
        target_sources(${target} PRIVATE "${source}")
        return()
    endif()

    file(GLOB_RECURSE resource_dependencies CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/*.rc"
        "${CMAKE_CURRENT_SOURCE_DIR}/*.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/res/*"
        "${BUILD_TOOLS_DIR}/include/*.h")
    set(resource_output "${CMAKE_CURRENT_BINARY_DIR}/${target}_resource.res")
    add_custom_command(
        OUTPUT "${resource_output}"
        COMMAND "${WINDRES_EXECUTABLE}"
            --preprocessor=mcpp.exe
            --preprocessor-arg=-e "--preprocessor-arg=${encoding}"
            -I "${BUILD_TOOLS_DIR}/include"
            -I "${CMAKE_CURRENT_SOURCE_DIR}"
            -I "${CMAKE_SOURCE_DIR}/include"
            -DRC_INVOKED=1 -DUNICODE=1 -D_UNICODE=1
            -i "${CMAKE_CURRENT_SOURCE_DIR}/${source}"
            -O res -o "${resource_output}"
        DEPENDS ${resource_dependencies} "${WINDRES_EXECUTABLE}" "${MCPP_EXECUTABLE}"
        WORKING_DIRECTORY "${BUILD_TOOLS_DIR}"
        COMMENT "Compiling ${source} with windres"
        VERBATIM)
    add_custom_target(${target}_resource_build DEPENDS "${resource_output}")
    add_dependencies(${target} ${target}_resource_build)
    target_link_libraries(${target} "${resource_output}")
    set_property(TARGET ${target} APPEND PROPERTY LINK_DEPENDS "${resource_output}")
endfunction()

if(MSVC)
    set(CMAKE_EXE_LINKER_FLAGS    "${CMAKE_EXE_LINKER_FLAGS} /MANIFEST:NO")
    set(CMAKE_MODULE_LINKER_FLAGS "${CMAKE_MODULE_LINKER_FLAGS} /MANIFEST:NO")
    set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} /MANIFEST:NO")
endif()

##############################################################################

# Unicode support
add_definitions(-DUNICODE=1 -D_UNICODE=1)

# Add include directories
include_directories(include)

##############################################################################

# Sub-directories
add_subdirectory(ime)
add_subdirectory(imepad)
add_subdirectory(ime_setup)
add_subdirectory(verinfo)
add_subdirectory(dict_compile)

# Build the dictionary data
add_custom_target(make_dict COMMAND cmd /C make_dict.bat
    DEPENDS res/basic.dat res/name.dat)
add_dependencies(make_dict dict_compile)

##############################################################################
