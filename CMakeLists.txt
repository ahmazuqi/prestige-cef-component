cmake_minimum_required(VERSION 3.19)
project(cef-component VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---------------------------------------------------------------------------
# open.mp SDK  –  clone with:
#   git clone --recursive https://github.com/openmultiplayer/open.mp-sdk
# Then set OMP_SDK_DIR to the clone path, or place the SDK as a subdirectory.
# ---------------------------------------------------------------------------
if(NOT DEFINED OMP_SDK_DIR)
    set(OMP_SDK_DIR "${CMAKE_CURRENT_SOURCE_DIR}/open.mp-sdk" CACHE PATH "Path to open.mp SDK root")
endif()

if(NOT EXISTS "${OMP_SDK_DIR}/CMakeLists.txt")
    message(FATAL_ERROR
        "[CEF] open.mp SDK not found at '${OMP_SDK_DIR}'.\n"
        "Either:\n"
        "  1) Set -DOMP_SDK_DIR=<path> pointing to the open.mp-sdk clone, or\n"
        "  2) Run: git clone --recursive https://github.com/openmultiplayer/open.mp-sdk ${OMP_SDK_DIR}")
endif()

add_subdirectory("${OMP_SDK_DIR}" omp-sdk EXCLUDE_FROM_ALL)

# ---------------------------------------------------------------------------
# Component target
# ---------------------------------------------------------------------------
add_library(cef-component SHARED
    src/CefComponent.cpp
    src/PawnNatives.cpp
)

target_include_directories(cef-component PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/sdk-patch"     # provides <amx/amx.h> shim (pawn.hpp)
    "${CMAKE_CURRENT_SOURCE_DIR}/include"       # exposes Server/Components/CEF/cef.hpp
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
)

target_link_libraries(cef-component PRIVATE OMP-SDK)

# open.mp components are .dll (Windows) or .so (Linux); no "lib" prefix on Linux
set_target_properties(cef-component PROPERTIES
    PREFIX ""
    OUTPUT_NAME "cef-component"
)

# ---------------------------------------------------------------------------
# Install
# ---------------------------------------------------------------------------
install(TARGETS cef-component
    LIBRARY DESTINATION components
    RUNTIME DESTINATION components
)

install(DIRECTORY include/
    DESTINATION include
)

# ---------------------------------------------------------------------------
# Info
# ---------------------------------------------------------------------------
message(STATUS "[CEF] Component configured. Output: cef-component.dll / cef-component.so")
message(STATUS "[CEF] Credit: ArSheeranDev")
