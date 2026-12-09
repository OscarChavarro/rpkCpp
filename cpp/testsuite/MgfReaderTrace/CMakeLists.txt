cmake_minimum_required(VERSION 3.10)
project(MgfReaderTrace LANGUAGES C CXX)

# Trace of the MGF reader's scene builder calls (doc/mgfPlan.md, gate G-trace)

# IEEE 754 floating point everywhere: no fast-math (no reassociation, no
# finite-math or reciprocal shortcuts) and no fused multiply-add contraction,
# so results do not depend on how the compiler rewrites an expression
if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU" OR CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-fno-fast-math -ffp-contract=off)
endif()

if(UNIX AND NOT APPLE)
    add_compile_options(-std=c++11 -Wall -Wextra -pedantic)
endif()

add_compile_options(-O3)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

file(GLOB MGF_READER_TRACE_SRC CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)

add_executable(mgfReaderTrace ${MGF_READER_TRACE_SRC})
target_include_directories(mgfReaderTrace PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
set_target_properties(mgfReaderTrace PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
target_link_libraries(mgfReaderTrace PRIVATE rpkBase vitral)
