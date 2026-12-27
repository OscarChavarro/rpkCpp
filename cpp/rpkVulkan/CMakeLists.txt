cmake_minimum_required(VERSION 3.10)
project(rpkVulkan LANGUAGES C CXX)

# RenderPark's pixel-based methods on the GPU, offline (no window): VITRAL's
# Vulkan 1.4 module (vitral_vulkan14) and the compute shaders of
# etc/vulkanShaders, which include VITRAL's etc/vulkanShaders
# (doc/vulkan.md). Built by the superbuild (cpp/CMakeLists.txt) only
# when VITRAL has that module and the machine the Vulkan SDK.

# IEEE 754 floating point everywhere: no fast-math (no reassociation, no
# finite-math or reciprocal shortcuts) and no fused multiply-add contraction,
# so results do not depend on how the compiler rewrites an expression
if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU" OR CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-fno-fast-math -ffp-contract=off)
endif()

if(UNIX AND NOT APPLE)
    add_compile_options(-std=c++11 -Wall -Wextra -pedantic)
endif()

if(APPLE)
    add_compile_options(-std=c++17 -Wall -pedantic)
endif()

add_compile_options(-O3)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

get_filename_component(RPK_VULKAN_ETC_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../etc/vulkanShaders" REALPATH)
set(RPK_VULKAN_SHADERS "${CMAKE_CURRENT_BINARY_DIR}/spir-v")
vitral_compile_vulkan_shaders(rpkVulkanShaders
    SRC "${RPK_VULKAN_ETC_DIR}"
    DST "${RPK_VULKAN_SHADERS}"
    INCLUDES "${VITRAL_HOME}/etc/vulkanShaders")

file(GLOB_RECURSE RPK_VULKAN_SRC CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/src/main/*.cpp
)

add_library(rpkVulkan SHARED ${RPK_VULKAN_SRC})
add_dependencies(rpkVulkan rpkVulkanShaders)

target_include_directories(rpkVulkan
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src/main
)

target_link_libraries(rpkVulkan
    PUBLIC
        rpkBase
        vitral_vulkan14
)

set_source_files_properties(
    ${CMAKE_CURRENT_SOURCE_DIR}/src/main/vsdk/toolkit/render/rpkVulkan/RpkVulkanDevice.cpp
    PROPERTIES COMPILE_DEFINITIONS
        "RPK_VULKAN_SHADERS=\"${RPK_VULKAN_SHADERS}\";VITRAL_VULKAN_SHADERS=\"${VITRAL_HOME}/cpp/vulkan14/build/etc/spir-v\"")

set_target_properties(rpkVulkan PROPERTIES
    OUTPUT_NAME rpkVulkan
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)
