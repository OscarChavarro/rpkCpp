cmake_minimum_required(VERSION 3.10)
project(rpk-superbuild LANGUAGES C CXX)

# IEEE 754 floating point everywhere: no fast-math (no reassociation, no
# finite-math or reciprocal shortcuts) and no fused multiply-add contraction,
# so results do not depend on how the compiler rewrites an expression
if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU" OR CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-fno-fast-math -ffp-contract=off)
endif()

option(RAYTRACING_ENABLED "Enable raytracing modules" ON)
option(FORCE_32BIT_UNIX_APPLE "Build 32-bit binaries on Linux/macOS (-m32)" ON)

get_filename_component(RPK_ROOT_DIR ${CMAKE_CURRENT_LIST_DIR} REALPATH)
# A build folder configured when base/ held a copy of VITRAL keeps its old path
if("${RPK_VITRAL_BINARY_DIR}" MATCHES "/base/build$")
    unset(RPK_VITRAL_BINARY_DIR CACHE)
endif()
set(RPK_VITRAL_BINARY_DIR "${RPK_ROOT_DIR}/build/vitral" CACHE PATH "Binary directory for the build of the base library of VITRAL")
set(RPK_BASE_BINARY_DIR "${RPK_ROOT_DIR}/rpkBase/build" CACHE PATH "Binary directory for the rpkBase-turboc library build")
set(RPK_RENDERPARK_BINARY_DIR "${RPK_ROOT_DIR}/testsuite/ApplicationCases/RenderparkApplication/build" CACHE PATH "Binary directory for the Renderpark application build")
set(RPK_MGF_READER_TRACE_BINARY_DIR "${RPK_ROOT_DIR}/testsuite/MgfReaderTrace/build" CACHE PATH "Binary directory for the MGF reader trace build")

# Layers: vitral-turboc (the base library of VITRAL's Turbo C++ port) <-
# rpkBase/ (RenderPark's radiosity, raytracing and scene classes) <- the
# RenderPark application. This port has no OpenGL viewer, so there is no
# rpkOpenGL1/.
#
# VITRAL is not copied into this repository: its library is built from the
# checkout of VITRAL given by VITRAL_HOME (by default ~/VITRAL/vitral), cloned
# from GitHub when it is missing (cmake/Vitral.cmake). The targets of this
# project link it as vitral-turboc.
list(APPEND CMAKE_MODULE_PATH "${RPK_ROOT_DIR}/cmake")
include(Vitral)
vitral_checkout(turboc)
vitral_add_turboc_base(${RPK_VITRAL_BINARY_DIR})
add_library(vitral-turboc ALIAS vitral_base)

add_subdirectory(
    ${RPK_ROOT_DIR}/rpkBase
    ${RPK_BASE_BINARY_DIR}
)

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
    if(RAYTRACING_ENABLED)
        set(RPK_CLASS_AUDIT_RAYTRACING on)
    else()
        set(RPK_CLASS_AUDIT_RAYTRACING off)
    endif()
    add_custom_target(classAudit ALL
        COMMAND ${CMAKE_COMMAND} -E env VITRAL_HOME=${VITRAL_HOME}
                ${Python3_EXECUTABLE} ${RPK_ROOT_DIR}/scripts/classAudit.py --raytracing ${RPK_CLASS_AUDIT_RAYTRACING}
        COMMENT "Duplicate-class audit of the link closure"
        VERBATIM)
else()
    message(WARNING "Python 3 not found: the duplicate-class audit (scripts/classAudit.py) will not run")
endif()
