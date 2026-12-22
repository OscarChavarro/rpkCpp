# Vitral (https://github.com/OscarChavarro/vitral), the toolkit this project
# is built on, is not copied into this repository: its modules are built from
# a checkout of Vitral, VITRAL_HOME.
#
#   VITRAL_HOME   -DVITRAL_HOME=<folder>, or the environment variable
#                 VITRAL_HOME, or by default ~/VITRAL/vitral
#
# vitral_checkout(<folder>...) makes sure that the checkout holds the given
# folders of the repository (cpp and pkgs: the shared build tree of Vitral
# needs the whole cpp folder):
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
# vitral_add_module(<module>) gives the target vitral_<module> (base, glfw,
# opengl4, alsa, xlib..., or audio and window, the libraries of the
# platform): the library of the shared build tree of Vitral,
# VITRAL_HOME/cpp/build, which is the one file of that library that every
# program uses (cpp/<module>/build/libvitral_<module>.so). This project never
# compiles a copy of it. The shared tree is configured when it has not been
# yet (without the Vitral test suite in a partial clone), and building this
# project builds there first, incrementally, the libraries it imports
# (cpp/cmake/vitralSharedLibraries.cmake of Vitral). VITRAL_CPP_BUILD_DIR (an
# environment variable) names another shared tree.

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

# A partial clone (vitral_checkout) has only the folders this project asks
# for: its shared tree is configured without the Vitral test suite, which
# needs more of the repository. A whole checkout keeps the configuration of
# Vitral itself (cpp/scripts/compile.sh).
function(_vitral_shared_configure_arguments)
    set(arguments "-DWITH_JPEG=ON")
    execute_process(COMMAND "${GIT_EXECUTABLE}" config --get core.sparseCheckout
        WORKING_DIRECTORY "${VITRAL_HOME}"
        OUTPUT_VARIABLE sparse
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET)
    if(sparse STREQUAL "true")
        list(APPEND arguments "-DVITRAL_BUILD_TESTS=OFF")
    endif()
    set(VITRAL_SHARED_CONFIGURE_ARGUMENTS "${arguments}" CACHE STRING
        "Options of the configuration of the shared tree of Vitral, when this project configures it")
endfunction()

# A macro: the variables of the file of Vitral belong to the folder that uses it
macro(vitral_add_module module)
    if(NOT COMMAND vitral_use_shared_libraries)
        if(NOT EXISTS "${VITRAL_HOME}/cpp/cmake/vitralSharedLibraries.cmake")
            message(FATAL_ERROR "Vitral: ${VITRAL_HOME} is older than the shared build tree of its libraries "
                                "(cpp/cmake/vitralSharedLibraries.cmake): bring it up to date")
        endif()
        _vitral_shared_configure_arguments()
        include("${VITRAL_HOME}/cpp/cmake/vitralSharedLibraries.cmake")
    endif()
    vitral_use_shared_libraries(${module})
endmacro()
