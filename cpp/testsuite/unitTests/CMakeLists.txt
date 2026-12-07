cmake_minimum_required(VERSION 3.14)
project(rpkUnitTests LANGUAGES C CXX)

# GoogleTest unit tests of rpkBase classes that are about to move to VITRAL
# (doc: /tmp/numericAnalysisRpkToVitralPlan.md, steps 1b and 1c). The sources
# keep the VITRAL test layout (src/test/vsdk/...), so at the move they go to
# VITRAL/cpp/base/src/test unchanged and this target is deleted.
# Built only with -DRPK_BUILD_UNIT_TESTS=ON (scripts/unitTests.sh).

# IEEE 754 floating point everywhere: no fast-math (no reassociation, no
# finite-math or reciprocal shortcuts) and no fused multiply-add contraction,
# so results do not depend on how the compiler rewrites an expression
if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU" OR CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-fno-fast-math -ffp-contract=off -Wall -Wextra -pedantic)
endif()

# GoogleTest 1.14 needs C++14; rpkBase itself stays C++11
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Same GoogleTest release as VITRAL/cpp/base/CMakeLists.txt
include(FetchContent)
FetchContent_Declare(
    googletest
    URL "https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip"
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()

add_executable(rpkUnitTests
    src/test/vsdk/toolkit/numericalAnalysis/cubatureRules/BoxCubatureRuleTest.cpp
    src/test/vsdk/toolkit/numericalAnalysis/cubatureRules/CubatureRuleTest.cpp
    src/test/vsdk/toolkit/numericalAnalysis/cubatureRules/QuadrilateralCubatureRuleTest.cpp
    src/test/vsdk/toolkit/numericalAnalysis/cubatureRules/TriangleCubatureRuleTest.cpp
    src/test/vsdk/toolkit/numericalAnalysis/lowDiscrepancySequences/FaureTest.cpp
    src/test/vsdk/toolkit/numericalAnalysis/lowDiscrepancySequences/HaltonTest.cpp
    src/test/vsdk/toolkit/numericalAnalysis/lowDiscrepancySequences/Niederreiter31Test.cpp
    src/test/vsdk/toolkit/numericalAnalysis/lowDiscrepancySequences/Niederreiter63Test.cpp
    src/test/vsdk/toolkit/numericalAnalysis/lowDiscrepancySequences/ScrambledHaltonTest.cpp
    src/test/vsdk/toolkit/numericalAnalysis/lowDiscrepancySequences/SobolTest.cpp
)

# Test support headers (hashes, oracles) are included by their path under src/test
target_include_directories(rpkUnitTests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src/test)

target_link_libraries(rpkUnitTests
    PRIVATE
        rpkBase
        GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(rpkUnitTests DISCOVERY_TIMEOUT 60)
