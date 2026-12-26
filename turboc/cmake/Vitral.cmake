# Vitral (https://github.com/OscarChavarro/vitral), the toolkit this project
# is built on, is not copied into this repository: its base library is built
# from a checkout of Vitral, VITRAL_HOME.
#
#   VITRAL_HOME   -DVITRAL_HOME=<folder>, or the environment variable
#                 VITRAL_HOME, or by default ~/VITRAL/vitral
#
# vitral_checkout(<folder>...) makes sure that the checkout holds the given
# folders of the repository (this port only needs turboc):
#
# - A missing VITRAL_HOME is cloned there with git, as a partial clone that
#   only checks out the folders that are asked for (some 20 MB instead of the
#   whole repository).
# - In a checkout made that way, the folders that are missing are added to it.
# - Any other checkout is used as it is, except that a clean build brings it
#   up to date (VITRAL_UPDATE, below), so the working copy of a Vitral
#   developer can be used.
#
# VITRAL_UPDATE (on by default; -DVITRAL_UPDATE=OFF or the environment
# variable VITRAL_UPDATE=OFF turns it off): there is no pinned version of
# Vitral. When a build folder is configured for the first time (a clean
# build), the checkout is brought to the latest commit of the main branch of
# its origin, with git fetch and a fast-forward merge. A checkout that is not
# on main (one left on a given commit or branch on purpose), that has changes
# in its tracked files or that has commits that are not in origin's main is
# used as it is, and so is any checkout when git fetch fails (no network).
# The configure output names the commit that the build uses.
#
# vitral_add_turboc_base(<binary folder>) gives the target vitral_base: the
# base library of the Turbo C++ port of Vitral (VITRAL_HOME/turboc/base),
# built by its own CMakeLists.txt with the options of this port. Its objects
# and its libvitral_base.so go to the given folder of this project and nothing
# is written in the checkout: unlike the cpp port, which links the one library
# of the shared build tree of Vitral, this port builds 32-bit programs by
# default, that cannot link the 64-bit library that Vitral builds for itself.

set(VITRAL_GIT_URL "https://github.com/OscarChavarro/vitral.git" CACHE STRING
    "Git repository that VITRAL_HOME is cloned from when it does not exist")

if(NOT VITRAL_HOME)
    if(NOT "$ENV{VITRAL_HOME}" STREQUAL "")
        set(VITRAL_HOME "$ENV{VITRAL_HOME}")
    elseif(NOT "$ENV{HOME}" STREQUAL "")
        set(VITRAL_HOME "$ENV{HOME}/VITRAL/vitral")
    else()
        set(VITRAL_HOME "$ENV{USERPROFILE}/VITRAL/vitral")
    endif()
endif()
file(TO_CMAKE_PATH "${VITRAL_HOME}" VITRAL_HOME)
get_filename_component(VITRAL_HOME "${VITRAL_HOME}" ABSOLUTE)

if(NOT DEFINED VITRAL_UPDATE)
    if(NOT "$ENV{VITRAL_UPDATE}" STREQUAL "")
        set(VITRAL_UPDATE "$ENV{VITRAL_UPDATE}")
    else()
        set(VITRAL_UPDATE ON)
    endif()
endif()

find_package(Git REQUIRED)

function(_vitral_git directory)
    execute_process(COMMAND "${GIT_EXECUTABLE}" ${ARGN}
        WORKING_DIRECTORY "${directory}"
        RESULT_VARIABLE result
        OUTPUT_VARIABLE output
        ERROR_VARIABLE output)
    if(NOT result EQUAL 0)
        message(FATAL_ERROR "Vitral: git ${ARGN} failed in ${directory}:\n${output}\n"
                            "Clone ${VITRAL_GIT_URL} by hand and give its folder with "
                            "-DVITRAL_HOME=<folder> or the environment variable VITRAL_HOME.")
    endif()
endfunction()

# Runs git in the checkout: <out> gets its output and <out>_RESULT its exit code.
function(_vitral_git_run out)
    execute_process(COMMAND "${GIT_EXECUTABLE}" ${ARGN}
        WORKING_DIRECTORY "${VITRAL_HOME}"
        RESULT_VARIABLE result
        OUTPUT_VARIABLE output
        ERROR_VARIABLE output
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_STRIP_TRAILING_WHITESPACE
        TIMEOUT 300)
    set(${out} "${output}" PARENT_SCOPE)
    set(${out}_RESULT "${result}" PARENT_SCOPE)
endfunction()

# Brings the checkout to the latest main of its origin, once per build folder
# (VITRAL_UPDATE). The fetch only writes FETCH_HEAD, so the remote-tracking
# branches of a developer (and the lease of a git push --force-with-lease)
# are left alone.
function(_vitral_update)
    if(NOT VITRAL_UPDATE OR VITRAL_UPDATED)
        return()
    endif()
    set(VITRAL_UPDATED TRUE CACHE INTERNAL "Vitral was updated for this build folder")
    _vitral_git_run(branch symbolic-ref --quiet --short HEAD)
    if(NOT branch_RESULT EQUAL 0 OR NOT branch STREQUAL "main")
        message(STATUS "Vitral: not updated, the checkout is not on its main branch")
        return()
    endif()
    _vitral_git_run(changes status --porcelain --untracked-files=no)
    if(NOT changes_RESULT EQUAL 0 OR NOT changes STREQUAL "")
        message(STATUS "Vitral: not updated, the checkout has local changes")
        return()
    endif()
    message(STATUS "Vitral: fetching the latest main of the origin of ${VITRAL_HOME}")
    _vitral_git_run(fetch fetch --quiet --refmap= origin main)
    if(fetch_RESULT EQUAL 0)
        _vitral_git_run(latest rev-parse --verify --quiet FETCH_HEAD^{commit})
    endif()
    if(NOT fetch_RESULT EQUAL 0 OR NOT latest_RESULT EQUAL 0)
        message(STATUS "Vitral: not updated, git fetch origin main failed: ${fetch}")
        return()
    endif()
    _vitral_git_run(behind merge-base --is-ancestor HEAD ${latest})
    if(NOT behind_RESULT EQUAL 0)
        message(STATUS "Vitral: not updated, the checkout has commits that are not in origin's main")
        return()
    endif()
    _vitral_git_run(merge merge --ff-only --quiet ${latest})
    if(NOT merge_RESULT EQUAL 0)
        message(STATUS "Vitral: not updated, git merge --ff-only failed: ${merge}")
    endif()
endfunction()

function(_vitral_missing_folders out)
    set(missing "")
    foreach(folder ${ARGN})
        if(NOT EXISTS "${VITRAL_HOME}/${folder}")
            list(APPEND missing "${folder}")
        endif()
    endforeach()
    set(${out} "${missing}" PARENT_SCOPE)
endfunction()

function(vitral_checkout)
    _vitral_missing_folders(missing ${ARGN})
    if(missing AND NOT EXISTS "${VITRAL_HOME}")
        message(STATUS "Vitral: cloning ${VITRAL_GIT_URL} into ${VITRAL_HOME}")
        get_filename_component(parent "${VITRAL_HOME}" DIRECTORY)
        file(MAKE_DIRECTORY "${parent}")
        _vitral_git("${parent}" clone --filter=blob:none --sparse "${VITRAL_GIT_URL}" "${VITRAL_HOME}")
        _vitral_git("${VITRAL_HOME}" sparse-checkout init --cone)
        _vitral_git("${VITRAL_HOME}" sparse-checkout set ${ARGN})
        set(VITRAL_UPDATED TRUE CACHE INTERNAL "Vitral was updated for this build folder")
    elseif(missing)
        execute_process(COMMAND "${GIT_EXECUTABLE}" config --get core.sparseCheckout
            WORKING_DIRECTORY "${VITRAL_HOME}"
            OUTPUT_VARIABLE sparse
            OUTPUT_STRIP_TRAILING_WHITESPACE
            ERROR_QUIET)
        if(NOT sparse STREQUAL "true")
            message(FATAL_ERROR "Vitral: ${VITRAL_HOME} has no ${missing}. Give the folder of a "
                                "checkout of ${VITRAL_GIT_URL} with -DVITRAL_HOME=<folder> or the "
                                "environment variable VITRAL_HOME.")
        endif()
        message(STATUS "Vitral: adding ${missing} to the checkout ${VITRAL_HOME}")
        _vitral_git("${VITRAL_HOME}" sparse-checkout add ${missing})
    endif()
    _vitral_missing_folders(missing ${ARGN})
    if(missing)
        message(FATAL_ERROR "Vitral: ${VITRAL_HOME} has no ${missing}")
    endif()

    get_property(reported GLOBAL PROPERTY VITRAL_CHECKOUT_REPORTED)
    if(reported)
        return()
    endif()
    set_property(GLOBAL PROPERTY VITRAL_CHECKOUT_REPORTED TRUE)
    if(EXISTS "${VITRAL_HOME}/.git")
        _vitral_update()
    endif()
    execute_process(COMMAND "${GIT_EXECUTABLE}" log -1 --format=%h\ %s
        WORKING_DIRECTORY "${VITRAL_HOME}"
        RESULT_VARIABLE result
        OUTPUT_VARIABLE head
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET)
    if(NOT result EQUAL 0)
        message(STATUS "Vitral: ${VITRAL_HOME} (not a git checkout)")
        return()
    endif()
    message(STATUS "Vitral: ${VITRAL_HOME} at ${head}")
endfunction()

# Finds the i386 runtime of a library: Debian and Ubuntu multiarch systems may
# only have that runtime (without the lib<name>.so link), and the headers of
# the native -dev package serve both architectures. <variable> is the one that
# the find module of CMake looks at before it searches by itself.
function(_vitral_find_library_32bit variable packages)
    find_library(${variable}
        NAMES ${ARGN}
        NAMES_PER_DIR
        PATHS /usr/lib/i386-linux-gnu /lib/i386-linux-gnu /usr/lib32 /usr/lib/i686-linux-gnu
        NO_DEFAULT_PATH)
    if(NOT ${variable})
        message(FATAL_ERROR "32-bit library not found (${variable}): install ${packages}")
    endif()
endfunction()

# The options of Vitral's library are cache variables, as its CMakeLists.txt
# (CMake 2.4) ignores normal ones. PNG is the format of the golden images and
# zlib reads the gzip-compressed scenes. This port is serial (Turbo C++ 3.0
# under DOS has no threads), and does not use JPEG nor TrueType fonts.
function(vitral_add_turboc_base binaryDir)
    if(TARGET vitral_base)
        return()
    endif()
    set(WITH_PNG ON CACHE BOOL "Vitral: PNG images" FORCE)
    set(WITH_ZLIB ON CACHE BOOL "Vitral: gzip-compressed files" FORCE)
    set(WITH_JPEG OFF CACHE BOOL "Vitral: JPEG images" FORCE)
    set(WITH_FREETYPE OFF CACHE BOOL "Vitral: TrueType fonts" FORCE)
    set(WITH_POSIX_THREADS OFF CACHE BOOL "Vitral: threads" FORCE)

    set(flags -O3)
    if((UNIX OR APPLE) AND FORCE_32BIT_UNIX_APPLE)
        # -mfpmath=sse keeps 32-bit float results consistent with the 64-bit cpp
        # reference build (the x87 default computes intermediates at 80 bits)
        list(APPEND flags -m32 -msse2 -mfpmath=sse)
        set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} -m32")
        if(NOT APPLE)
            _vitral_find_library_32bit(PNG_LIBRARY "libpng-dev and libpng16-16:i386" png16 png libpng16.so.16)
            _vitral_find_library_32bit(ZLIB_LIBRARY "zlib1g-dev and zlib1g:i386" z libz.so.1)
        endif()
    endif()
    # Vitral's CMakeLists.txt goes on without a library that it does not find
    find_package(PNG REQUIRED)
    find_package(ZLIB REQUIRED)

    add_subdirectory("${VITRAL_HOME}/turboc/base" "${binaryDir}")
    target_compile_options(vitral_base PRIVATE ${flags})
    target_include_directories(vitral_base INTERFACE "${VITRAL_HOME}/turboc/base/src/main")
    # Not the LIBRARY_OUTPUT_PATH of Vitral, which is inside the checkout
    set_target_properties(vitral_base PROPERTIES LIBRARY_OUTPUT_DIRECTORY "${binaryDir}")
endfunction()
