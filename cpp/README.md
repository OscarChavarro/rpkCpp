# C++ Notes for rpkCpp

This document contains the C++-specific checklist and modernization notes.
For program usage, screenshots and run/build examples, see the main README:
[../README.md](../README.md).
The command line of `rpk` (every option, its default and the module it
belongs to) is in the manual, [../doc/man.txt](../doc/man.txt), whose option
reference is generated from `rpk --help` (`scripts/usageDocs.sh --refresh`).

## Library layout

The build (`CMakeLists.txt` of this folder) stacks four targets:

| Folder | Target | Contents |
| --- | --- | --- |
| `cpp/base` of the VITRAL checkout | `libvitral_base.so` (target `vitral`) | VITRAL, built from the checkout given by `VITRAL_HOME` (see below) |
| `rpkBase/` | `librpkBase.so` | RenderPark's own classes: Galerkin, stochastic relaxation and random walk radiosity, raytracers and raycasters, scene model, the MGF scene builder `scene/builder/MgfRpkSceneBuilder`, support classes (the MGF reader, VITRAL's `io/geometry/mgf`, and the tone mapping operators, VITRAL's `common/color/toneMapping`, are in VITRAL) |
| `rpkOpenGL1/` | `librpkOpenGL1.so` | Interactive viewer and visual debug tools over fixed-function OpenGL 1 and GLUT (only with `WITH_OPENGL`) |
| `testsuite/ApplicationCases/RenderparkApplication/` | `rpk` | The program: command line, options and the rendering driver |

`rpkBase` and `rpkOpenGL1` keep the `vsdk/toolkit/...` include paths their files had inside VITRAL.
VITRAL is not copied into this repository: `vitral_base` is the one `libvitral_base.so` of the shared
build tree (`cpp/build`, the library in `cpp/base/build`) of a checkout of
[VITRAL](https://github.com/OscarChavarro/vitral), `VITRAL_HOME` (`-DVITRAL_HOME=<folder>` or the
environment variable; by default `~/VITRAL/vitral`). This project never compiles a copy of it: building it
builds the library there first, incrementally, and configures that tree when it has not been yet. When the
folder does not exist, CMake clones it there with git, as a partial clone of the folders the build needs
(`cmake/Vitral.cmake`). A clean build (a new build folder) brings the checkout to the latest commit of
VITRAL's `main` when that is a fast-forward of a checkout on `main` without local changes
(`-DVITRAL_UPDATE=OFF` turns it off); any other checkout is used as it is. A VITRAL file changes in VITRAL. No VITRAL OpenGL 1 or OpenGL 4 file (`cpp/opengl1`,
`cpp/opengl4` in VITRAL) is used.

## Parallel final tracing after Random Walk

Run Soda with 72 workers as part of parallel performance comparisons, for
example `scripts/runAllParallel.sh --threads 72 08_soda`. Check its completion
status and include it in the image and timing reports. Its earlier serial
runtime does not describe the 72-worker run.

With `--radiance-method random-walk --raytracing-method stochastic-raytracing`,
`--threads N` enables parallel final image tracing when `N > 1`. For example,
on Linux with the first socket mapped to CPUs 0–17 and 36–53, run from `cpp/`:

```bash
taskset -c 0-17,36-53 ./scripts/13_floorStochasticRaytracingRandomWalk.sh --threads 36
```

The radiosity iterations run serially. The parallel tracer requires BRDF
sampling and falls back to serial tracing when stored radiance, or coherent or
correlated sampling, is requested. Parallel results are
reproducible across worker counts, but use a different random sequence from
the serial golden image. Omit the option or use `--threads 1` for the
historical serial result.

For test 13, `scripts/testReviewResults.sh` detects parallel final tracing in
the run log. It compares the output and golden images at 50% size, with a normalized RMSE limit of 0.006. The limit
allows for the parallel random sequence (the measured 72-worker result is
0.00481165); serial runs keep the exact image check.

## Modernized features from original ANSI C to current C++-11 code

This is a full rewrite with the following features:
- Project controlled by CMake instead of make.
- Code ported from a mix of K&C + ancient C++ to C++ 2011.
- Avoid usage of very old coding styles:
  - Avoid using union structs.
  - Avoid using goto in favor of structured programming.
  - Avoid using pointer arithmetic.
- Custom-made operations and data structures replaced in favor of standard ones:
  - Pools library for memory allocator replaced by standard ANSI C malloc (intermediate step).
  - ANSI C malloc/free operators replaced by C++ new/delete (final step).
  - New Java-style basic datastructures.
- Motif GUI removed in favor of command line only basic algorithms.
- Code syntax and format modernized.
- Code compiling without warnings on modern C++ compilers.
- Some clean code ideas applied:
  - Most smells from SonarLint/clang-tidy cleaned.
  - Variable names refactor to be self-explanatory.
  - Removing redundant comments from code that is self-explanatory.
  - Const parameter and methods used when possible to reinforce read-only / immutable elements.
  - Enums and classes organized on its own header modules, avoiding the inclusion of several structures on single module.
- Exotic C++ specific features unused (makes it easy to port code to other languages):
  - Vanilla printf style functions preferred over `<<` streams.
  - Avoid the use of iterators and STL library.
  - Avoid the use of operator overload in favor of old style plain class methods.
  - Avoid the use of pre-processor based (`#define`) macros for constants in favor of const typed variables.
  - Avoid the use of pre-processor based (`#define`) macros for functions in favor of inline methods.
  - Avoid the use of pre-processor based (`#define`) macros for generic code.
- Reorganization in to new packages structure for clarity at software architecture level.
- Memory leak free after valgrind analysis.
- Use of global variables set to a minimum possible, replaced by parameters.
- Lots of dead code removal.
- Lots of reworkings on moving `#define` macros to inline functions, functions to class methods,
  revisited in-code comments documentation, standard naming style and much more.
- References to papers and books on code has been downloaded to `../doc` folder to ease the algorithm study process.
- Ported to several architectures, including MacOSX, Windows, Linux on Intel/x86, ARM, RiscV, etc.
- Proper class hierarchies introduced where their application is evident.
- Object-oriented programming implemented using C++ features:
  - Using `static_cast` and `reinterpret_cast` instead of simple old C++-style casts.
  - Replacing pointer to callback functions with class hierarchies using inheritance overloaded methods.

## Modernized OOP design

Some clean code and SOLID object-oriented programming (OOP) principles and best practices has been applied:
- All functions and variables where organized in to classes (methods and attributes).
- Single class or enum per `.h`/`.cpp` module.
- Inspired in ports and adapters / hexagonal architecture:
  - Infrastructure code has been decoupled from business logic.
  - Basic operating system, filesystem and other operations where abstracted in a Java-like organization targeted to migrate this program to other languages easily.
  - There are no system `#include` classes in headers outside "java" abstraction. This means all classes are "pure" business logic.
- No friend classes or methods.
- Keyword `using` instead of old-fashioned `typedef`.

## Re-entrant code

Basic original code has been carefully converted to re-entrant code:
- All variables are class members (attributes).
- There are no global variables in the project, and no global variables on the module scope.
- There are no static variables.
- Immutable variables are annotated as const.
- Code does not depend on external libraries, so re-entrant issues and share resource issues are minimized.
- Basic non re-entrant functions as such `strtok` are not used.
- Methods are idempotent? (pending to check).

Note that operations does not use `mutex` or other sync methods, that responsibilities are on higher level in the using application.

Input/output package is not re-entrant.

## Using clang-tidy linter

Can check pending warnings/smells using:

```bash
clang-tidy -checks='-*,modernize-use-nullptr,google-readability-casting' src/**/*.cpp -- -std=c++17 -Isrc -I/usr/include/c++/ -I/usr/include/c++/11 -I/usr/include/x86_64-linux-gnu/c++/11
```
