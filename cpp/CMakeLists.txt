cmake_minimum_required(VERSION 3.10)
project(rpk-superbuild LANGUAGES C CXX)

# IEEE 754 floating point everywhere: no fast-math (no reassociation, no
# finite-math or reciprocal shortcuts) and no fused multiply-add contraction,
# so results do not depend on how the compiler rewrites an expression
if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU" OR CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-fno-fast-math -ffp-contract=off)
endif()

option(WITH_RAYTRACING "Enable raytracing modules" ON)
option(WITH_OPENGL "Enable OpenGL modules" ON)
option(WITH_VULKAN "Run the pixel-based methods on the GPU (--vulkan) when VITRAL has its Vulkan module" ON)

get_filename_component(RPK_ROOT_DIR ${CMAKE_CURRENT_LIST_DIR} REALPATH)
set(RPK_BASE_BINARY_DIR "${RPK_ROOT_DIR}/rpkBase/build" CACHE PATH "Binary directory for the rpkBase library build")
set(RPK_OPENGL1_BINARY_DIR "${RPK_ROOT_DIR}/rpkOpenGL1/build" CACHE PATH "Binary directory for the rpkOpenGL1 library build")
set(RPK_VULKAN_BINARY_DIR "${RPK_ROOT_DIR}/rpkVulkan/build" CACHE PATH "Binary directory for the rpkVulkan library build")
set(RPK_RENDERPARK_BINARY_DIR "${RPK_ROOT_DIR}/testsuite/ApplicationCases/RenderparkApplication/build" CACHE PATH "Binary directory for the Renderpark application build")
set(RPK_MGF_READER_TRACE_BINARY_DIR "${RPK_ROOT_DIR}/testsuite/MgfReaderTrace/build" CACHE PATH "Binary directory for the MGF reader trace build")

# Layers: vitral (the VITRAL library) <- rpkBase/ (RenderPark's radiosity,
# raytracing and scene classes) <- rpkOpenGL1/ (OpenGL 1 viewer, only
# WITH_OPENGL) and rpkVulkan/ (pixel-based methods on the GPU, only
# WITH_VULKAN, over VITRAL's vitral_vulkan14) <- the RenderPark application.
#
# VITRAL is not copied into this repository: vitral_base is the one
# libvitral_base.so of the shared build tree of the checkout of VITRAL given by
# VITRAL_HOME (by default ~/VITRAL/vitral), cloned from GitHub when it is
# missing (cmake/Vitral.cmake); this project never compiles a copy of it. Its
# targets link it as vitral.
list(APPEND CMAKE_MODULE_PATH "${RPK_ROOT_DIR}/cmake")
include(Vitral)
vitral_checkout(cpp pkgs)
vitral_add_module(base)
add_library(vitral ALIAS vitral_base)

add_subdirectory(
    ${RPK_ROOT_DIR}/rpkBase
    ${RPK_BASE_BINARY_DIR}
)

if(WITH_OPENGL)
    add_subdirectory(
        ${RPK_ROOT_DIR}/rpkOpenGL1
        ${RPK_OPENGL1_BINARY_DIR}
    )
endif()

# rpkVulkan/ (the pixel-based methods on the GPU, doc/vulkan.md): only
# with raytracing, when the shared tree of VITRAL has its Vulkan module and
# the machine has the Vulkan SDK with glslc. Without it, --vulkan ends with an
# error and everything else is the same.
set(RPK_HAS_VULKAN OFF)
if(WITH_VULKAN AND WITH_RAYTRACING
        AND EXISTS "${VITRAL_SHARED_BUILD_DIR}/vitralExports/vitral_vulkan14.cmake")
    find_package(Vulkan)
    if(Vulkan_FOUND AND Vulkan_GLSLC_EXECUTABLE)
        vitral_checkout(etc/vulkanShaders)
        vitral_add_module(vulkan14)
        include("${VITRAL_HOME}/cpp/cmake/vulkanShaders.cmake")
        set(RPK_HAS_VULKAN ON)
    endif()
endif()
message(STATUS "Pixel-based methods on the GPU (--vulkan): ${RPK_HAS_VULKAN}")
if(RPK_HAS_VULKAN)
    add_subdirectory(
        ${RPK_ROOT_DIR}/rpkVulkan
        ${RPK_VULKAN_BINARY_DIR}
    )
endif()

add_subdirectory(
    ${RPK_ROOT_DIR}/testsuite/ApplicationCases/RenderparkApplication
    ${RPK_RENDERPARK_BINARY_DIR}
)

# Trace of the MGF reader's scene builder calls (doc/mgfPlan.md, gate G-trace)
add_subdirectory(
    ${RPK_ROOT_DIR}/testsuite/MgfReaderTrace
    ${RPK_MGF_READER_TRACE_BINARY_DIR}
)

# T0 duplicate-class audit: two definitions of one class name in the link
# closure fail the build (scripts/classAudit.py; known debt in classAudit.allow)
find_package(Python3 COMPONENTS Interpreter)
if(Python3_Interpreter_FOUND)
    if(WITH_RAYTRACING)
        set(RPK_CLASS_AUDIT_RAYTRACING on)
    else()
        set(RPK_CLASS_AUDIT_RAYTRACING off)
    endif()
    add_custom_target(classAudit ALL
        COMMAND ${Python3_EXECUTABLE} ${RPK_ROOT_DIR}/scripts/classAudit.py --raytracing ${RPK_CLASS_AUDIT_RAYTRACING}
        COMMENT "Duplicate-class audit of the link closure"
        VERBATIM)
else()
    message(WARNING "Python 3 not found: the duplicate-class audit (scripts/classAudit.py) will not run")
endif()
