# RenderPark on Vulkan 1.4

The pixel-based methods of RenderPark (`--raytracing-method ray-matting`,
`ray-casting`, `stochastic-raytracing`, `bidirectional-path-tracing`) run on
the GPU with `--vulkan`, offline: no window and no surface. The image goes to
the same files as the image of the CPU. Only the C++ port has it: the library
`cpp/rpkVulkan` and the shaders of `etc/vulkanShaders/renderPark`, over
VITRAL's `vitral_vulkan14` (VITRAL's `doc/vulkan.md`).

## Use

```text
rpk scene.mgf --raytracing-method METHOD ... --vulkan
    [--vulkan-precision single|double] [--vulkan-method gpu-compute|rtx]
```

- `--vulkan-precision double` computes as the CPU does (the images of ray
  matting, ray casting and stochastic raytracing are the CPU ones);
  `single` (the default) is faster and differs on isolated pixels.
- `--vulkan-method gpu-compute` (the default) walks the hierarchy of the faces
  in the shader; `rtx` asks the ray tracing hardware for the faces along a
  ray (ray queries, `VK_KHR_ray_query`). Both give the same images.
- The options exist in every build (`doc/man.txt` is the help of the default
  build). A build without the module, a device without Vulkan 1.4 (or without
  ray queries for `rtx`, or without double precision for `double`), or a
  method, scene or option that the device does not have ends with a message
  that names it. Nothing falls back to the CPU.

Every ray tracer, of the CPU and of the device, prints the net time of its
tracing in seconds, as `<name>: net ray tracing time 0.0498 secs.`
(`RayTracingTime` of rpkBase): on the CPU the loop over the pixels (for ray
casting also the identifier buffer that gives the face of each pixel), on the
device the submissions of the passes (`VulkanRowSubmitter::computeRows`).
Reading and preparing the scene, the tables of the device, the pipelines, the
readback, the sum of the splats on the host and the export of the image are
outside. With `--bidirectional-path-tracing-save-subsequent-images` the
export of those images is inside.

The device runs:

| Method | What the device has | Against the CPU |
|---|---|---|
| ray matting | the samples of the CPU (erand48 jumped ahead per pixel), the pixel filters | double: the CPU image |
| ray casting | the radiance of Galerkin, stochastic Jacobi, random walk, discontinuity meshing and the photon map (global map) at the hit | double: the CPU image |
| stochastic raytracing | the defaults of the options (BSDF sampling of all the components, one scattering sample, all the lights, no frame coherent or correlated sampling) | double: the image of the parallel CPU pass (`--threads` > 1 with random walk); in distribution otherwise |
| bidirectional path tracing | the defaults (no SPaRs, density estimation, spike elimination or subsequent images), sub-paths of 16 nodes at most | in distribution: other random numbers |

Scenes with a background, textures or transmission are refused by the path
tracers.

## Layout

```text
cpp/rpkVulkan/                     library rpkVulkan, built only when VITRAL has
  CMakeLists.txt                   vulkan14 and the machine the Vulkan SDK
  src/main/vsdk/toolkit/render/rpkVulkan/
    RpkVulkanDevice                VITRAL's VulkanComputeDevice and the scene of the last image
    RpkVulkanSceneTables           faces + hierarchy + camera as flat tables
    RpkVulkanRayMattingPass        one image of rayMatting.comp
    RpkVulkanRayMatter             RayTracer of ray matting on the device
    RpkVulkanRadianceTables        a solution as the shading tables of a shader
    RpkVulkanGalerkinTables        Galerkin
    RpkVulkanStochasticTables      stochastic Jacobi and random walk
    RpkVulkanDiscontinuityTables   discontinuity meshing
    RpkVulkanPhotonTables          photon map (global map)
    RpkVulkanRayCastingPass        one image of rayCasting.comp
    RpkVulkanRayCaster             RayTracer of ray casting on the device
    RpkVulkanPathTables            lights, faces, Phong materials of the path tracers
    RpkVulkanStochasticRaytracingTables  those plus the sampling of stochastic raytracing
    RpkVulkanStochasticRaytracingPass    one image of stochasticRaytracing.comp
    RpkVulkanStochasticRaytracer   RayTracer of stochastic raytracing on the device
    RpkVulkanBidirectionalPathTracingTables  path tables plus depths and lights of BPT
    RpkVulkanBidirectionalPathTracingPass    one image of bidirectionalPathTracing.comp
    RpkVulkanBidirectionalPathTracer   RayTracer of bidirectional path tracing on the device
    RpkVulkanRayTracers            the methods that the device has
etc/vulkanShaders/renderPark/      compiled to SPIR-V at build time (no SPIR-V
                                   is kept); they include VITRAL's etc/vulkanShaders
  sceneTables.glsl                 layout of the tables
  pixelFilters.glsl
  shadingTables.glsl               bindings, regular leaf, basis, Gouraud
  galerkinRadiance.glsl
  stochasticRadiance.glsl
  discontinuityRadiance.glsl
  photonRadiance.glsl
  stochasticRaytracingTables.glsl  the tables of the path tracers
  pathArithmetic.glsl              Vector3Dd arithmetic of the path tracers
  bidirectionalPathTracingTables.glsl
  rayMatting.comp
  rayCasting.comp                  one pipeline per radiance method
  stochasticRaytracing.comp
  bidirectionalPathTracing.comp
cpp/testsuite/ApplicationCases/RenderparkApplication/src/
  options/VulkanOptions            --vulkan, --vulkan-precision, --vulkan-method
  device/DeviceRaytracing.h        picks the RayTracer of the device
  device/DeviceRaytracingVulkan.cpp   with rpkVulkan
  device/DeviceRaytracingAbsent.cpp   without it: --vulkan ends with an error
```

The planar faces, their hierarchy and ray queries, the camera rays, the random
sequences, the scattering of the Phong material and the Galerkin bases are
modules of VITRAL (its `doc/vulkan.md`, *Modules for other integrators*), with
their packers and tests.

Each stage has four variants (`// variant:` lines, VITRAL's
`cmake/vulkanShaders.cmake`): `<stage>.spv`, `.double.spv` (`DOUBLE_PRECISION`),
`.rtx.spv` and `.rtx.double.spv` (`HARDWARE_RAYS`).

## Design

| # | Decision |
|---|---|
| D1 | Compute shaders, core Vulkan 1.4, as povCpp. Hardware ray tracing is the same compute shaders with ray queries (D12). |
| D2 | `--vulkan` runs the pixel-based method on the device; `--vulkan-precision` picks the number type of the shaders, `--vulkan-method` how they find faces. |
| D3 | No fallback to the CPU: what the device does not have ends with a message that names it. |
| D4 | The image of the device goes through the same `ScreenBuffer` as the CPU one: same tone mapping, same writers, same file names. The device computes radiances (or matte values); the host adds them to the buffer. |
| D5 | The face test is a GLSL copy of `PlanarFaceTable::rangeHit` and `PlanarFaceParametrization` with the same operations in the same order (`precise`, no contraction). It is VITRAL's `geometry/planarFaces.glsl`, a module of `PlanarFaceTable` and not of a `Geometry`. |
| D6 | The hierarchy of the device is a `BinnedSahHierarchy` over the padded face boxes of `SceneQuery::prepare`; the faces go to the device in its primitive order, so a leaf is a range of the face table. |
| D7 | Random numbers that the CPU draws from one `erand48` sequence (ray matting) are drawn on the device from the same sequence: each pixel jumps ahead to its first draw. |
| D8 | Gates compare with the golden images of the CPU (`cpp/etc/goldenImagesForTests`) or with the CPU image of the same options. Double precision aims at the CPU image; single precision is measured (AE, pixels over 1 %, PSNR). |
| D9 | The radiance methods of ray casting share one shader, `rayCasting.comp`; the specialization constant `RADIANCE_METHOD` keeps only the code of one method in each pipeline. What the host keeps out of the hot loop (values at vertices, material albedos, the shape of a kd-tree) is computed on the host with the C++ of rpkBase and VITRAL and uploaded. |
| D10 | Stochastic raytracing computes each pixel as the parallel final pass of the CPU does (`StochasticRaytracer::traceRandomWalkInParallel`): the counter-based `SplitMix64Sequence` of the pixel, 64 bit words as `uvec2`. Against a serial CPU image (one `drand48` stream) it agrees in distribution only. |
| D11 | Bidirectional path tracing draws from the `SplitMix64Sequence` of each pixel and is compared by the means of the images and the convergence of their difference with the samples. The contributions of the paths with one eye node land on any pixel: without atomic floating point in VITRAL's session, each sample writes them to a splat table of a band of rows and the host adds them in pixel and sample order, so the image is deterministic. |
| D12 | `--vulkan-method rtx` keeps the compute shaders and replaces VITRAL's `planarFaceHierarchy.glsl` with `planarFaceRayQueries.glsl` (`GL_EXT_ray_query`): the acceleration structure holds one box per face (the padded box of `SceneQuery`, grown by 1e-5 of the size of the scene because the hardware walks a single precision copy of the ray), and each box it proposes is tested with `faceHit` in the precision of the shader. The faces are not given to the hardware as triangles: a quadrilateral split in two and the hit rule of the hardware would change the hits, and the parameters of the hit. So `rtx` also has a double precision variant, and gives the images of `gpu-compute`. On a tie at the same distance the face later in the table wins (the hierarchy takes the one it visits last); the images of the cases below show no such difference. VITRAL got `VulkanSession::isRayQueryEnabled` and a `VulkanComputePipeline::cmdBind` with an acceleration structure. |

## Verification

`cpp/scripts/testVulkan.py` is the gate: 11 cases in the two precisions and
with the two methods, against the CPU, within the limits of
`cpp/scripts/vulkanLimits.txt` (metrics of VITRAL's
`scripts/imageSimilarity.py`). Before a change that must not alter any image,
`--capture`; after it, `--frozen`.

The C++ corpus (`cpp/scripts/runAllParallel.sh`) does not run `--vulkan`.
The cases of `floor_gloss.mgf` (cameras and options of `cpp/scripts/1x_*.sh`)
and of the cube and the corridor were compared as follows (2026-12-25 to
2026-12-26, RTX 3060).

- **Ray matting**, scene 10 at 1920x1080: AE 0 against the golden image in
  both precisions.
- **Ray casting**, double precision against the CPU image of the same
  options: AE 0 for scene 11 (Galerkin, 17460 elements), the cube (Galerkin
  with and without ambient term and backface culling; stochastic Jacobi flat,
  smooth, linear; random walk cubic and indirect only; discontinuity meshing
  smooth and flat; photon map with and without precomputed irradiance), the
  corridor (Galerkin; discontinuity meshing, 15984 faces, 4.4 M local
  triangles) and floor_gloss (random walk, photon map). Single precision: at
  most 792 pixels differ, at most 488 by more than 1 % (discontinuity meshing
  with smooth shading, at shadow boundaries, where the mesh has thin
  triangles), PSNR 61 or more.
- **Stochastic raytracing**, scene 13 at 1920x1080 with 100 samples per pixel
  against the parallel CPU: AE 0 in double precision; single precision AE
  544, 79 pixels over 1 %, PSNR 78.6. The golden image of 13 is the serial
  CPU image (the script without `--threads`, AE 0); the corpus run with
  `--threads` takes the parallel pass, which `testReviewResults.sh` compares
  by its RMSE at 50 % (0.00494 against the bound 0.006, the device image
  being that parallel image). Scenes 14 and 17 (stochastic Jacobi,
  serial CPU) agree in their means (0.10821 0.14204 0.11691 against 0.10821
  0.14204 0.11690).
- **Bidirectional path tracing**, scene 12: the means agree (at 320x180 with
  256 samples 0.26980 0.34337 0.30936 on the CPU, 0.26981 0.34333 0.30934 on
  the device), and the PSNR of the difference grows by 5.9 dB from 64 to 256
  samples, as noise does (6.0 dB); the difference image has no structure.
  The same with other depths and without light importance.
- **rtx**: cases 10, 11, 12, 13, 14 and 17 at 320x180 and at 1920x1080, in
  both precisions, give the image of `gpu-compute` (AE 0); at 1920x1080 the
  double precision images of 10 and 11 are their golden images and that of
  13 the image of the CPU with 72 threads (AE 0).
- The image of the device is the same in every run.

The tables of the solution are filled by the C++ of rpkBase and VITRAL, which
got read getters for it.

The compiled shaders are kept in `$XDG_CACHE_HOME/rpkCpp` (`~/.cache/rpkCpp`
by default), so the seconds of the driver are paid once; the folder can be
deleted at any time.

## Performance

Seconds, 2026-12-26, scenes of `floor_gloss.mgf` (2056 faces) at 1920x1080:
`cpp/scripts/1x_*.sh` with `--threads 72` on the CPU (two sockets, 72
threads) against a GeForce RTX 3060. The device columns are the time of the
image measured before the net time existed (`image ... secs` in the log: the passes, the readback and, in
bidirectional path tracing, the sum of the splats on the host), second run
of each, with the pipeline in the cache of the driver. The CPU column is the
pixel stage: the wall clock of the CPU run less that of a device run without
its image and its scene tables. The machine was shared with other jobs (load
26 to 65 during the CPU runs; an earlier set under load 117 gave up to four
times more for the CPU), so the CPU times are an upper bound.

| Case | Method | CPU | `gpu-compute` single | `gpu-compute` double | `rtx` single | `rtx` double | CPU / best GPU |
|---|---|---|---|---|---|---|---|
| 10 | ray matting, 8 samples, serial on the CPU | 12.7 | 0.100 | 0.252 | 0.085 | 0.144 | 150 |
| 11 | ray casting of Galerkin, serial | 0.6 (V3; not separable from the solution here) | 0.232 | 0.429 | 0.200 | 0.591 | 3 |
| 12 | bidirectional path tracing, 1 sample, serial | 10.4 | 1.05 | 2.09 | 1.12 | 2.17 | 10 |
| 13 | stochastic raytracing over random walk, 100 samples, 72 threads | 13.6 | 1.84 | 31.7 | 1.40 | 13.8 | 10 |
| 14 | stochastic raytracing over stochastic Jacobi, 10 samples, serial | 39.3 | 0.407 | 2.41 | 0.352 | 1.16 | 112 |
| 17 | the same, importance driven | 35.5 | 0.376 | 2.88 | 0.306 | 1.20 | 116 |

- `rtx` halves or better the double precision images that trace many rays
  (13, 14, 17): the hierarchy walk in double precision is slow on a GPU whose
  double rate is 1/64 of the single one, and the hardware walks the boxes in
  single precision while only the face tests stay in double. In single
  precision `rtx` gains 15 to 25 % on those scenes and nothing on the cheap
  ones (2056 faces is a small scene for a hierarchy).
- Bidirectional path tracing on the device is bound by the splat tables of
  D11 (read back and added on the host in order), not by the rays.
- The serial CPU loops (10, 12, 14, 17) are where the device gains most; the
  parallel final pass of 13 is 10 times slower than the device in single
  precision, and as fast as `rtx` in double precision.

## Limits

- Single precision differs from the CPU on isolated pixels (silhouettes,
  shadow boundaries, thin triangles of discontinuity meshing).
- The photon map uses at most 256 reconstruction photons and unbalanced parts
  of depth 128; the glossy lobes use the `rpow` of VITRAL's `real.glsl`, whose
  exp and log are approximations (no difference in the cases above).
- Images over 2^24 pixels are refused in single precision.
- The first run after a change of a shader spends up to 28 s (double) or 8 s
  (single) in the driver compiling the pipeline; its shader cache keeps it for
  the next runs.
