# Java Notes

## Library layout

The build (`settings.gradle` of this folder) stacks four Gradle modules:

| Folder | Module | Contents |
| --- | --- | --- |
| `base/` | `:base` | Only the VITRAL files RenderPark takes, byte-identical to `~/VITRAL/vitral/java/base/src/main` (list in `scripts/vitralSubset.txt`) |
| `awt/` | `:awt` | VITRAL's AWT image persistence plugin (`ImagePersistenceAwt`, PNG output through `javax.imageio`), byte-identical to `~/VITRAL/vitral/java/awt/src/main` (list in `scripts/vitralAwtSubset.txt`); the program only needs it at run time |
| `rpkBase/` | `:rpkBase` | RenderPark's own classes: Galerkin, stochastic relaxation and random walk radiosity, raytracers and raycasters, scene model, MGF reader, support classes (the tone mapping operators come from VITRAL's `common/color/toneMapping` in `base/`); it also builds the native random number generator of `pkgs/` |
| `rpkOpenGL1/` | `:rpkOpenGL1` | Interactive viewer and visual debug tools over fixed-function OpenGL 1 (JOGL) |
| `testsuite/ApplicationCases/RenderparkApplication/` | `:testsuite:ApplicationCases:RenderparkApplication` | The program: command line, options and the rendering driver |

`rpkBase` and `rpkOpenGL1` keep the `vsdk.toolkit...` packages their files had inside `base/`.
`scripts/vitralSubset.sh --check ~/VITRAL/vitral` compares `base/` and `awt/` with VITRAL byte for byte and fails on
any file of their `src/main` that is not in its list; a VITRAL file changes in VITRAL first and comes in
with `--refresh`. No VITRAL JOGL file (`java/jogl2`, `java/jogl4` in VITRAL) is used, so there is no
VITRAL OpenGL copy here.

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

`-gr-threads N` enables parallel final tracing with `RandomWalk` and
`StochasticRaytracing` when `N > 1`. To run the corpus case from `java/`:

```bash
./scripts/runAllParallel.sh --threads 4 13_floorStochasticRaytracingRandomWalk
```

The radiosity iterations run serially. The final trace requires BRDF sampling
and falls back to serial tracing with stored radiance, coherent or correlated
sampling, or the legacy voxel grid. Each pixel has its own sample
sequence, so parallel results are reproducible across worker counts. The
historical serial render uses a different sequence.

## Native random number generator (Panama)

The stochastic methods (ray matting, stratified sampling, stochastic raytracing and Jacobi, Random
Walk, bidirectional path tracing, photon maps) draw from `vsdk.toolkit.common.Random`, which mirrors
the C library's `drand48`/`srand48`/`seed48` used by the C++ port, so the Java images can match the C++
golden images. It has two implementations of the same 48-bit generator:

- **Native** (default; the `-nativeRNG` option turns it off): calls glibc's own functions through
  `librpkNativeRandom.so` (`pkgs/nativeRandomNumberGenerator`, built by CMake from the `rpkBase` Gradle
  build) with the Foreign Function & Memory API of Project Panama. JDK 17 only has it as the incubator
  module `jdk.incubator.foreign`, so `rpkBase` is compiled with `--add-modules jdk.incubator.foreign`
  and javac always prints `warning: using incubating module(s)`; that warning has no `-Xlint` key, and
  `-nowarn` would hide every other warning. The API is final from JDK 22 on, as `java.lang.foreign`.
- **Pure Java** (fallback, also used when the library cannot be loaded): the same linear congruential
  generator as glibc (multiplier `0x5DEECE66D`, addend `0xB`, 48-bit state starting at zero, as glibc's
  unseeded state). `erand48` is always computed this way. The TypeScript port only has this
  implementation (`Random48.ts`) and reaches the same parity.

No other code in the JVM uses libc's global `drand48` state, so both implementations should give the
same sequence, which would make the native library, its CMake step and the incubator module removable.
This is kept as it is for now. **Pending, not yet done:** render the stochastic corpus scenes (10 to 17)
with `-nativeRNG` off and compare them with the native runs and the golden images, and measure which
implementation is faster (a native downcall per `drand48` against the inlined Java arithmetic under
the `synchronized` methods).

## Running with JOGL

To run the JOGL demo with JNI native libraries:

```bash
./gradlew --stop
gradle --no-daemon :rpkOpenGL1:runHelloWorldJOGL
```
