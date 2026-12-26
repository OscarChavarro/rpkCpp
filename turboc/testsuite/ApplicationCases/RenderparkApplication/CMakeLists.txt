cmake_minimum_required(VERSION 3.10)
project(RenderparkApplicationTurboc LANGUAGES C CXX)

# IEEE 754 floating point everywhere: no fast-math (no reassociation, no
# finite-math or reciprocal shortcuts) and no fused multiply-add contraction,
# so results do not depend on how the compiler rewrites an expression
if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU" OR CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-fno-fast-math -ffp-contract=off)
endif()

option(RAYTRACING_ENABLED "Enable raytracing modules" ON)
option(FORCE_32BIT_UNIX_APPLE "Build 32-bit binaries on Linux/macOS (-m32)" ON)

# VITRAL's C++98 layer uses long long where the compiler has it
# (Cpp98Support, String, System): -pedantic would flag every use
if(UNIX AND NOT APPLE)
    add_compile_options(-Wall -Wextra -pedantic -Wno-long-long)
endif()

if(APPLE)
    add_compile_options(-Wall -pedantic -Wno-long-long)
endif()

add_compile_options(-O3)

if((UNIX OR APPLE) AND FORCE_32BIT_UNIX_APPLE)
    # -mfpmath=sse keeps 32-bit float results consistent with the 64-bit cpp
    # reference build (the x87 default computes intermediates at 80 bits)
    add_compile_options(-m32 -msse2 -mfpmath=sse)
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -m32")
endif()

set(CMAKE_CXX_STANDARD 98)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)

file(GLOB_RECURSE RPK_APP_SRC CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp
)

if(NOT RAYTRACING_ENABLED)
    list(FILTER RPK_APP_SRC EXCLUDE REGEX "/Raytrace\\.cpp$")
endif()

add_executable(rpk ${RPK_APP_SRC})

target_include_directories(rpk
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

set_target_properties(rpk PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

if(RAYTRACING_ENABLED)
    target_compile_definitions(rpk PRIVATE RAYTRACING_ENABLED)
endif()

target_link_libraries(rpk PRIVATE rpkBase-turboc vitral-turboc)
