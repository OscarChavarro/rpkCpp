# Java Notes

## Library layout

The build (`settings.gradle` of this folder) stacks these Gradle modules:

| Folder | Module | Contents |
| --- | --- | --- |
| `java/base` of the VITRAL checkout | `co.cubestudio:base` | VITRAL, from the checkout given by `VITRAL_HOME` (see below) |
| `java/awt` of the VITRAL checkout | `co.cubestudio:awt` | VITRAL's AWT image persistence plugin (`ImagePersistenceAwt`, PNG output through `javax.imageio`); the program only needs it at run time |
| `rpkBase/` | `:rpkBase` | RenderPark's own classes: Galerkin, stochastic relaxation and random walk radiosity, raytracers and raycasters, scene model, the MGF scene builder `scene/builder/MgfRpkSceneBuilder`, support classes (the MGF reader, VITRAL's `io/geometry/mgf`, and the tone mapping operators, VITRAL's `common/color/toneMapping`, come from VITRAL) |
| `rpkOpenGL1/` | `:rpkOpenGL1` | Interactive viewer and visual debug tools over fixed-function OpenGL 1 (JOGL) |
| `testsuite/ApplicationCases/RenderparkApplication/` | `:testsuite:ApplicationCases:RenderparkApplication` | The program: command line, options and the rendering driver |

`rpkBase` and `rpkOpenGL1` keep the `vsdk.toolkit...` packages their files had inside VITRAL.
VITRAL is not copied into this repository: `settings.gradle` includes the Java port (`java/`) of a checkout of
[VITRAL](https://github.com/OscarChavarro/vitral), `VITRAL_HOME` (`-PvitralHome=<folder>` or the environment
variable; by default `~/VITRAL/vitral`), as the included build `vitral` (its tasks are `:vitral:base:jar`, ...).
When the folder does not exist, it is cloned there with git, as a partial clone. A clean build (one without
`rpkBase/build`) brings the checkout to the latest commit of VITRAL's `main` when that is a fast-forward of a
checkout on `main` without local changes (`-PvitralUpdate=false` turns it off); any other checkout is used as it
is. A VITRAL file changes in VITRAL. No VITRAL JOGL file
(`java/jogl2`, `java/jogl4` in VITRAL) is used.

## Command line

The program declares its options with VITRAL's `vsdk.toolkit.common.commandLineOptions` (in VITRAL,
see its `doc/commandLineOptions.md`), in the option groups of
`testsuite/ApplicationCases/RenderparkApplication/src/main/java/vsdk/toolkit/app/options/`
(`RpkCommandLine` and one `*Options` class per module), the classes, names, help texts and defaults
of the C++ port. `RpkApplication.applyOptions` writes the values into the modules in the C++ order,
and the window system options (`-display`, `-geometry`, `-title`, `-iconic`) reach the visual
debugger through `GlutDebugTools.executeGlutGui`; AWT can not open another display, so `-display` is
reported and ignored. `rpk --help` and `--print-configuration` print the same text as the C++
program; the manual is [../doc/man.txt](../doc/man.txt). The scene scripts pass the options as one
`--args` string (split on blanks), so an option value can not contain a blank and a shell comment
must stay outside the quotes.

RenderPark's lineal algebra is VITRAL's: the immutable `Vector2Df`, `Vector3Df`, `Vector4Df`,
`Matrix4x4f` and `Matrix2x2`. A method that the C++ port writes with a vector output pointer either
returns the vector or takes a one-element array as output holder.

## Image output through VITRAL

As in the C++ port, the images are written by VITRAL's `ImagePersistence`: `render/ImageOutputTarget`
chooses the format from the file name extension (`.png` and `.ppm` for display RGB, `.pic` for the high
dynamic range radiances in Radiance's RGBE format, `ImagePersistenceRgbe` over a
`RGBImageFloatUncompressed`), and `ScreenBuffer.writeFile` fills the image (tone mapped and gamma
corrected for display RGB). RenderPark's own `DkColor` and image output handles were removed, as were
its copies of `CoordinateSystem`, `CoordinateAxis` and `PersistenceElement`, which are VITRAL's now
(`CoordinateSystem.setFromZAxis` and `rectangularToSphericalCoord` take their epsilon as a parameter);
`Numeric` moved to `vsdk.toolkit.skin`. VITRAL's Java port writes PNG through a plugin found by
reflection, `ImagePersistenceAwt`, so the program needs the `:awt` module on its class path (a run
without it logs "Helper class not available, not saving PNG image" and leaves an empty file). The
corpus writes `output/<image>.png`, compared with the PNG golden images of the C++ port.

## Parallel final tracing after Random Walk

`--threads N` enables parallel final tracing with `--radiance-method random-walk` and
`--raytracing-method stochastic-raytracing` when `N > 1`. To run the corpus case from `java/`:

```bash
./scripts/runAllParallel.sh --threads 4 13_floorStochasticRaytracingRandomWalk
```

The radiosity iterations run serially. The final trace requires BRDF sampling
and falls back to serial tracing with stored radiance, coherent or correlated
sampling, or the legacy voxel grid. Each pixel has its own sample
sequence, so parallel results are reproducible across worker counts. The
historical serial render uses a different sequence.

## Random number generation

The stochastic methods (ray matting, stratified sampling, stochastic raytracing and Jacobi, Random
Walk, bidirectional path tracing, photon maps) draw from VITRAL's
`vsdk.toolkit.mathCore.numericalAnalysis.pseudoRandomNumberGeneration.Rand48`, a pure Java version of the C
library's `drand48`/`srand48`/`seed48`/`erand48`, bit identical to glibc (multiplier `0x5DEECE66D`,
addend `0xB`, 48-bit state starting at zero, as glibc's unseeded state), as the C++, TypeScript and
TurboC ports do, so the Java images can match the C++ golden images. Stratified sampling is VITRAL's
`vsdk.toolkit.mathCore.numericalAnalysis.monteCarlo.StratifiedSampling2D`; a pixel traced in parallel takes
its samples from its own `SplitMix64Sequence`.

The former native generator (`vsdk.toolkit.common.Random`, glibc's functions called through
`librpkNativeRandom.so` and the incubator module `jdk.incubator.foreign`, chosen with `-nativeRNG`)
was removed on 2026-12-08 by owner decision: on scene 13 it was not meaningfully faster than the pure
Java `Rand48` (38.3 s against 39.6 s on average, overlapping ranges, identical images), and the
rendering code no longer used it. The port needs no native library and no JVM module options.

## Running with JOGL

To run the JOGL demo with JNI native libraries:

```bash
./gradlew --stop
gradle --no-daemon :rpkOpenGL1:runHelloWorldJOGL
```
